#include <QCoreApplication>
#include <QTcpServer>
#include <QTcpSocket>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFile>
#include <QUrl>
#include <QUrlQuery>
#include <QUuid>
#include <QThread>
#include <QtConcurrent/QtConcurrent>
#include <QWebSocketServer>
#include <QWebSocket>
#include <QDebug>

#include "db/Database.h"
#include "db/UserRepository.h"
#include "db/ModelRepository.h"
#include "db/JobRepository.h"
#include "db/PrinterRepository.h"
#include "db/ResinRepository.h"

#include <MeshCore/Mesh.h>
#include <MeshCore/StlParser.h>
#include <MeshCore/MeshValidator.h>
#include <Orientation/AutoOrient.h>
#include <Slicer/SlicerParams.h>
#include <Slicer/Layer.h>
#include <Slicer/SliceEngine.h>
#include <Rasterizer/Rasterizer.h>
#include <FileFormats/Sl1Writer.h>

// ==================== JWT ====================
static QString generateToken(const QString& userId)
{
    QByteArray payload = QString("%1:%2").arg(userId).arg(QDateTime::currentSecsSinceEpoch()).toUtf8();
    QByteArray hash = QCryptographicHash::hash(payload + "secret_salt", QCryptographicHash::Sha256);
    return (payload.toBase64(QByteArray::Base64UrlEncoding) + "." + hash.toBase64(QByteArray::Base64UrlEncoding));
}

static QString verifyToken(const QString& token)
{
    QStringList parts = token.split('.');
    if (parts.size() != 2) return QString();
    QByteArray payload = QByteArray::fromBase64(parts[0].toUtf8(), QByteArray::Base64UrlEncoding);
    QByteArray expectedHash = QCryptographicHash::hash(payload + "secret_salt", QCryptographicHash::Sha256);
    QByteArray gotHash = QByteArray::fromBase64(parts[1].toUtf8(), QByteArray::Base64UrlEncoding);
    if (expectedHash != gotHash) return QString();
    QString payloadStr = QString::fromUtf8(payload);
    QStringList payloadParts = payloadStr.split(':');
    if (payloadParts.size() < 1) return QString();
    return payloadParts[0];
}

static QString extractUserId(const QString& authHeader)
{
    if (!authHeader.startsWith("Bearer ")) return QString();
    QString token = authHeader.mid(7).trimmed();
    return verifyToken(token);
}

// ==================== WebSocket ====================
static QWebSocketServer* wsServer = nullptr;
static QMap<QString, QWebSocket*> wsSubscribers;

static void sendWsMessage(QWebSocket* socket, const QJsonObject& msg)
{
    if (socket && socket->state() == QAbstractSocket::ConnectedState) {
        socket->sendTextMessage(QString(QJsonDocument(msg).toJson(QJsonDocument::Compact)));
    }
}

// ==================== HTTP ====================
struct HttpRequest {
    QString method;
    QString path;
    QMap<QString, QString> headers;
    QByteArray body;
    QMap<QString, QString> queryParams;
    QByteArray formFileData;
    QString formFileName;
};

struct HttpResponse {
    int status = 200;
    QString contentType = "application/json";
    QByteArray body;
    QMap<QString, QString> headers;
    QString asyncJobId;
};

static QString s_frontendPath;

static QByteArray buildResponse(const HttpResponse& resp)
{
    QMap<int, QString> st = {{200,"OK"},{201,"Created"},{204,"No Content"},{400,"Bad Request"},
        {401,"Unauthorized"},{403,"Forbidden"},{404,"Not Found"},{409,"Conflict"},
        {422,"Unprocessable Entity"},{500,"Internal Server Error"}};
    QByteArray r;
    r.append(QString("HTTP/1.1 %1 %2\r\n").arg(resp.status).arg(st.value(resp.status,"Unknown")).toUtf8());
    r.append("Access-Control-Allow-Origin: *\r\nAccess-Control-Allow-Methods: GET, POST, DELETE, OPTIONS\r\nAccess-Control-Allow-Headers: Content-Type, Authorization\r\n");
    if (!resp.contentType.isEmpty()) r.append(QString("Content-Type: %1\r\n").arg(resp.contentType).toUtf8());
    for (auto it = resp.headers.constBegin(); it != resp.headers.constEnd(); ++it)
        r.append(QString("%1: %2\r\n").arg(it.key(), it.value()).toUtf8());
    r.append(QString("Content-Length: %1\r\nConnection: close\r\n\r\n").arg(resp.body.size()).toUtf8());
    r.append(resp.body);
    return r;
}

static QByteArray jsonOk(const QJsonObject& obj) { return QJsonDocument(obj).toJson(QJsonDocument::Compact); }
static QByteArray jsonErr(const QString& e, const QString& d) {
    QJsonObject o; o["error"]=e; if(!d.isEmpty())o["details"]=d; return jsonOk(o);
}
static QJsonObject jsonParse(const QByteArray& b) { return QJsonDocument::fromJson(b).object(); }

// ==================== Раздача статики ====================
static HttpResponse serveStatic(const QString& path)
{
    HttpResponse resp;
    QString filePath = s_frontendPath + path;

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        resp.status = 404;
        resp.body = jsonErr("not_found", filePath);
        return resp;
    }

    resp.body = file.readAll();
    file.close();

    if (path.endsWith(".html") || path == "/") resp.contentType = "text/html; charset=utf-8";
    else if (path.endsWith(".css")) resp.contentType = "text/css";
    else if (path.endsWith(".js")) resp.contentType = "application/javascript";
    else if (path.endsWith(".png")) resp.contentType = "image/png";
    else resp.contentType = "application/octet-stream";

    return resp;
}

// ==================== Слайсинг ====================
void processSlicingJob(const QString& jobId)
{
    qDebug() << "Slicing started:" << jobId;

    QJsonObject job;
    {
        QSqlQuery q(Database::instance().db());
        q.prepare("SELECT id, user_id, model_id, params_json, status FROM jobs WHERE id = ?");
        q.addBindValue(jobId); q.exec();
        if (q.next()) {
            job["job_id"] = q.value(0).toString();
            job["user_id"] = q.value(1).toString();
            job["model_id"] = q.value(2).toString();
            job["params"] = QJsonDocument::fromJson(q.value(3).toString().toUtf8()).object();
            job["status"] = q.value(4).toString();
        }
    }
    if (job.isEmpty() || job["status"].toString() != "processing") { qDebug() << "Bad state"; return; }

    QString modelId = job["model_id"].toString();
    QJsonObject params = job["params"].toObject();

    QSqlQuery q(Database::instance().db());
    q.prepare("SELECT file_path, original_name FROM models WHERE id = ?"); q.addBindValue(modelId); q.exec();
    if (!q.next()) { JobRepository::updateStatus(jobId, "failed", "", "Model not found"); return; }
    QString stlPath = q.value(0).toString();
    QString modelName = q.value(1).toString();

    StlResult sr = StlParser::parse(stlPath);
    if (!sr.success) { JobRepository::updateStatus(jobId, "failed", "", sr.errorMessage); return; }
    ValidationResult vr = MeshValidator::validate(sr.mesh);
    if (!vr.isValid) { JobRepository::updateStatus(jobId, "failed", "", vr.errorMessage); return; }
    Mesh mesh = sr.mesh;

    if (params.value("auto_orientation").toBool(true)) {
        OrientationResult orient = AutoOrient::findBestOrientation(mesh);
        if (orient.success) { for (auto& v : mesh.vertices) v = orient.rotation * v; mesh.computeBoundingBox(); }
    }

    QString outputFileName = modelName;
    if (outputFileName.endsWith(".stl", Qt::CaseInsensitive)) {
        outputFileName = outputFileName.left(outputFileName.length() - 4);
    }
    outputFileName += ".sl1";

    SlicerParams sp;
    sp.layerHeightMicrons = params.value("layer_height_microns").toInt(50);
    sp.exposureTimeMs = params.value("exposure_time_ms").toInt(2500);
    sp.bottomLayers = params.value("bottom_layers").toInt(6);
    sp.bottomExposureMs = params.value("bottom_exposure_ms").toInt(30000);
    sp.outputResolutionX = params.value("output_resolution_x").toInt(1920);
    sp.outputResolutionY = params.value("output_resolution_y").toInt(1080);
    sp.pixelSizeMicrons = params.value("pixel_size_microns").toInt(50);
    sp.autoOrientation = false;
    QString outputPath = QString("data/results/%1/%2").arg(jobId).arg(outputFileName);
    QDir().mkpath(QFileInfo(outputPath).absolutePath());
    sp.outputFilePath = outputPath;

    SliceEngine engine;
    QVector<Layer> layers = engine.slice(mesh, sp);
    if (layers.isEmpty()) { JobRepository::updateStatus(jobId, "failed", "", "Slicing produced 0 layers"); return; }

    double pmm = sp.pixelSizeMicrons / 1000.0;
    QVector<QImage> images = Rasterizer::rasterizeAll(layers, sp.outputResolutionX, sp.outputResolutionY, pmm);

    if (!Sl1Writer::write(layers, images, sp, outputPath)) {
        JobRepository::updateStatus(jobId, "failed", "", "Failed to write SL1"); return;
    }

    JobRepository::updateStatus(jobId, "completed", outputPath, "");

    if (wsSubscribers.contains(jobId)) {
        QJsonObject msg; msg["type"]="completed"; msg["job_id"]=jobId;
        msg["download_url"]=QString("/api/jobs/%1/download").arg(jobId);
        sendWsMessage(wsSubscribers[jobId], msg);
    }
}

// ==================== Роутер ====================
HttpResponse routeRequest(const HttpRequest& req)
{
    HttpResponse resp;

    if (req.method == "OPTIONS") { resp.status=204; resp.body.clear(); return resp; }

    if (req.method == "GET" && !req.path.startsWith("/api/")) {
        QString p = (req.path == "/") ? "/index.html" : req.path;
        return serveStatic(p);
    }

    QString uid = extractUserId(req.headers.value("authorization",""));

    auto ok = [&](int s, const QJsonObject& o) { resp.status=s; resp.body=jsonOk(o); };
    auto er = [&](int s, const QString& e, const QString& d="") { resp.status=s; resp.body=jsonErr(e,d); };

    // Auth
    if (req.path=="/api/auth/register" && req.method=="POST") {
        auto b = jsonParse(req.body);
        if (b["login"].toString().isEmpty()||b["password"].toString().isEmpty()) { er(422,"validation_failed","login and password required"); return resp; }
        QString id = UserRepository::createUser(b["login"].toString(), b["password"].toString());
        if (id.isEmpty()) { er(409,"login_already_exists"); return resp; }
        ok(201, {{"user_id",id},{"login",b["login"]},{"message","registered"}}); return resp;
    }
    if (req.path=="/api/auth/login" && req.method=="POST") {
        auto b = jsonParse(req.body);
        QString id = UserRepository::authenticate(b["login"].toString(), b["password"].toString());
        if (id.isEmpty()) { er(401,"invalid_credentials"); return resp; }
        ok(200, {{"token",generateToken(id)},{"user_id",id}}); return resp;
    }
    if (uid.isEmpty()) { er(401,"unauthorized"); return resp; }

    // Models
    if (req.path=="/api/models" && req.method=="POST") {
        if (req.formFileData.isEmpty()) { er(422,"validation_failed","file required"); return resp; }
        if (req.formFileData.size()>20*1024*1024) { er(422,"file_too_large","max 20 MB"); return resp; }
        QString mid = Database::generateId();
        QString dir = QString("data/uploads/%1").arg(uid); QDir().mkpath(dir);
        QString fp = QString("%1/%2.stl").arg(dir).arg(mid);
        QFile of(fp); if (!of.open(QIODevice::WriteOnly)) { er(500,"internal_error"); return resp; }
        of.write(req.formFileData); of.close();
        StlResult sr = StlParser::parse(fp);
        if (!sr.success) { of.remove(); er(422,"invalid_file",sr.errorMessage); return resp; }
        if (sr.mesh.triangleCount()>500000) { of.remove(); er(422,"too_many_triangles","max 500000"); return resp; }
        ModelRepository::addModel(uid, req.formFileName, fp, sr.mesh.triangleCount(),
            sr.mesh.maxBox.x()-sr.mesh.minBox.x(), sr.mesh.maxBox.y()-sr.mesh.minBox.y(),
            sr.mesh.maxBox.z()-sr.mesh.minBox.z(), (int)req.formFileData.size());
        QJsonObject r; r["model_id"]=mid; r["name"]=req.formFileName;
        r["size_mb"]=req.formFileData.size()/(1024.0*1024.0); r["triangle_count"]=sr.mesh.triangleCount();
        r["dimensions_mm"]=QJsonObject{{"x",sr.mesh.maxBox.x()-sr.mesh.minBox.x()},
            {"y",sr.mesh.maxBox.y()-sr.mesh.minBox.y()},{"z",sr.mesh.maxBox.z()-sr.mesh.minBox.z()}};
        ok(201, r); return resp;
    }
    if (req.path=="/api/models" && req.method=="GET") {
        ok(200, {{"models",ModelRepository::getModelsByUser(uid)}}); return resp;
    }
    if (req.path.startsWith("/api/models/") && req.method=="GET") {
        QString s = req.path.mid(12);
        if (s.endsWith("/file")) {
            auto m = ModelRepository::getModelById(s.left(s.length()-5), uid);
            if (m.isEmpty()) { er(404,"not_found"); return resp; }
            QFile f(m["file_path"].toString()); if (!f.open(QIODevice::ReadOnly)) { er(404,"not_found"); return resp; }
            resp.contentType="application/octet-stream"; resp.body=f.readAll(); f.close(); return resp;
        }
        auto m = ModelRepository::getModelById(s, uid);
        if (m.isEmpty()) { er(404,"not_found"); return resp; }
        ok(200, m); return resp;
    }
    if (req.path.startsWith("/api/models/") && req.method=="DELETE") {
        QString mid = req.path.mid(12);
        if (ModelRepository::hasActiveJobs(mid)) { er(409,"model_in_use","active jobs exist"); return resp; }
        auto m = ModelRepository::getModelById(mid, uid);
        if (!m.isEmpty()) QFile::remove(m["file_path"].toString());
        ModelRepository::deleteModel(mid, uid);
        ok(200, {{"message","deleted"}}); return resp;
    }

    // Jobs
    if (req.path=="/api/jobs" && req.method=="POST") {
        auto b = jsonParse(req.body);
        if (ModelRepository::getModelById(b["model_id"].toString(),uid).isEmpty()) { er(404,"model_not_found"); return resp; }
        if (b["params"].toObject().value("layer_height_microns").toInt(50)<=0) { er(422,"validation_failed","layer_height must be > 0"); return resp; }
        QString jid = JobRepository::createJob(uid, b["model_id"].toString(), b["params"].toObject());
        if (jid.isEmpty()) { er(500,"internal_error"); return resp; }
        QJsonObject r; r["job_id"]=jid; r["status"]="queued";
        r["created_at"]=QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
        resp.status=201; resp.body=jsonOk(r);
        resp.asyncJobId = jid;
        return resp;
    }
    if (req.path=="/api/jobs" && req.method=="GET") {
        ok(200, {{"jobs",JobRepository::getJobsByUser(uid, req.queryParams.value("status"))}}); return resp;
    }
    if (req.path.startsWith("/api/jobs/") && req.method=="GET") {
        QString s = req.path.mid(10);
        if (s.endsWith("/download")) {
            QString jid = s.left(s.length()-9);
            auto j = JobRepository::getJobById(jid, uid);
            if (j.isEmpty()) { er(404,"not_found"); return resp; }
            if (j["status"].toString()!="completed") { er(409,"not_ready","job status: "+j["status"].toString()); return resp; }
            QFile f(j["output_path"].toString());
            if (!f.open(QIODevice::ReadOnly)) { er(404,"not_found"); return resp; }
            QString downloadName = QFileInfo(j["output_path"].toString()).fileName();
            resp.contentType="application/octet-stream";
            resp.headers["Content-Disposition"]="attachment; filename=\"" + downloadName.toUtf8() + "\"";
            resp.body=f.readAll(); f.close(); return resp;
        }
        auto j = JobRepository::getJobById(s, uid);
        if (j.isEmpty()) { er(404,"not_found"); return resp; }
        ok(200, j); return resp;
    }
    if (req.path.startsWith("/api/jobs/") && req.method=="DELETE") {
        QString jid = req.path.mid(10);
        auto j = JobRepository::getJobById(jid, uid);
        if (!j.isEmpty() && !j["output_path"].isUndefined()) QFile::remove(j["output_path"].toString());
        JobRepository::deleteJob(jid, uid);
        ok(200, {{"message","deleted"}}); return resp;
    }

    // Printers
    if (req.path=="/api/printers" && req.method=="GET") {
        ok(200, {{"printers",PrinterRepository::getPrintersByUser(uid)}}); return resp;
    }
    if (req.path=="/api/printers" && req.method=="POST") {
        auto b = jsonParse(req.body);
        if (b["name"].toString().isEmpty()) { er(422,"validation_failed","name required"); return resp; }
        QString id = PrinterRepository::addPrinter(uid, b["name"].toString(),
            b["resolution_x"].toInt(1920), b["resolution_y"].toInt(1080), b["pixel_size_microns"].toInt(50));
        if (id.isEmpty()) { er(500,"internal_error"); return resp; }
        ok(201, {{"id",id},{"name",b["name"]}}); return resp;
    }
    if (req.path.startsWith("/api/printers/") && req.method=="DELETE") {
        QString pid = req.path.mid(14);
        PrinterRepository::deletePrinter(pid, uid);
        ok(200, {{"message","deleted"}}); return resp;
    }

    // Resins
    if (req.path=="/api/resins" && req.method=="GET") {
        ok(200, {{"resins",ResinRepository::getResinsByUser(uid)}}); return resp;
    }
    if (req.path=="/api/resins" && req.method=="POST") {
        auto b = jsonParse(req.body);
        if (b["name"].toString().isEmpty()) { er(422,"validation_failed","name required"); return resp; }
        QString id = ResinRepository::addResin(uid, b["name"].toString(),
            b["exposure_time_ms"].toInt(2500), b["bottom_exposure_ms"].toInt(30000), b["bottom_layers"].toInt(6));
        if (id.isEmpty()) { er(500,"internal_error"); return resp; }
        ok(201, {{"id",id},{"name",b["name"]}}); return resp;
    }
    if (req.path.startsWith("/api/resins/") && req.method=="DELETE") {
        QString rid = req.path.mid(12);
        ResinRepository::deleteResin(rid, uid);
        ok(200, {{"message","deleted"}}); return resp;
    }

    er(404,"not_found"); return resp;
}

// Парсер HTTP
static HttpRequest parseRequest(const QByteArray& raw)
{
    HttpRequest req;
    QString data = QString::fromUtf8(raw);
    QStringList lines = data.split("\r\n");
    if (lines.isEmpty()) return req;
    auto fl = lines[0].split(' ');
    if (fl.size()>=2) {
        req.method = fl[0].toUpper();
        QString full = fl[1]; int qp = full.indexOf('?');
        if (qp>=0) { req.path=full.left(qp); QUrlQuery q(full.mid(qp+1));
            for (auto& i : q.queryItems()) req.queryParams[i.first]=i.second; }
        else req.path=full;
    }
    int i=1;
    for (; i<lines.size() && !lines[i].isEmpty(); ++i) {
        int cp = lines[i].indexOf(':');
        if (cp>=0) req.headers[lines[i].left(cp).trimmed().toLower()] = lines[i].mid(cp+1).trimmed();
    }
    int bs = data.indexOf("\r\n\r\n");
    if (bs>=0) req.body = raw.mid(bs+4);
    QString ct = req.headers.value("content-type","");
    if (ct.startsWith("multipart/form-data")) {
        int bp = ct.indexOf("boundary=");
        if (bp>=0) {
            QString bd = ct.mid(bp+9).trimmed(); QByteArray bdb = ("--"+bd).toUtf8();
            QString bstr = QString::fromUtf8(req.body);
            int fnp = bstr.indexOf("filename=\""); if (fnp>=0) {
                int fne = bstr.indexOf("\"",fnp+10); req.formFileName = bstr.mid(fnp+10,fne-fnp-10); }
            int hde = bstr.indexOf("\r\n\r\n");
            if (hde>=0) { QByteArray fd = req.body.mid(hde+4);
                int be = fd.lastIndexOf(bdb); if (be>=0) fd=fd.left(be-2);
                req.formFileData = fd; }
        }
    }
    return req;
}

// ==================== main ====================
int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);

    s_frontendPath = QCoreApplication::applicationDirPath() + "/../../../apps/Frontend";

    QDir().mkpath("data/uploads"); QDir().mkpath("data/results"); QDir().mkpath("data/temp");
    Database::instance().open("data/sla-slicer.db");

    wsServer = new QWebSocketServer("WS", QWebSocketServer::NonSecureMode);
    wsServer->listen(QHostAddress::Any, 8081);
    QObject::connect(wsServer, &QWebSocketServer::newConnection, [&]() {
        QWebSocket* s = wsServer->nextPendingConnection();
        QObject::connect(s, &QWebSocket::textMessageReceived, [s](const QString& m) {
            auto o = QJsonDocument::fromJson(m.toUtf8()).object();
            if (o["type"].toString()=="subscribe" && !o["job_id"].toString().isEmpty()) {
                wsSubscribers[o["job_id"].toString()] = s;
                sendWsMessage(s, {{"type","subscribed"},{"job_id",o["job_id"]}});
            }
        });
    });

    QTcpServer* http = new QTcpServer(&app);
    http->listen(QHostAddress::Any, 8080);
    QObject::connect(http, &QTcpServer::newConnection, [http, &app]() {
        while (http->hasPendingConnections()) {
            QTcpSocket* s = http->nextPendingConnection();
            QObject::connect(s, &QTcpSocket::readyRead, [s, &app]() {
                QByteArray raw = s->readAll();
                HttpRequest req = parseRequest(raw);
                HttpResponse resp = routeRequest(req);
                s->write(buildResponse(resp));
                s->flush();
                s->close();
                s->deleteLater();

                if (!resp.asyncJobId.isEmpty()) {
                    QString jid = resp.asyncJobId;
                    QMetaObject::invokeMethod(qApp, [jid]() {
                        JobRepository::updateStatus(jid, "processing");
                        QtConcurrent::run([jid]() { processSlicingJob(jid); });
                    }, Qt::QueuedConnection);
                }
            });
        }
    });

    qDebug() << "Backend running. HTTP: :8080, WebSocket: :8081";
    return app.exec();
}
