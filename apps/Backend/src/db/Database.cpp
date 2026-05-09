#include "Database.h"

Database& Database::instance()
{
    static Database inst;
    return inst;
}

bool Database::open(const QString& dbPath)
{
    m_db = QSqlDatabase::addDatabase("QSQLITE");
    m_db.setDatabaseName(dbPath);
    if (!m_db.open()) {
        return false;
    }
    createTables();
    return true;
}

void Database::close()
{
    if (m_db.isOpen()) {
        m_db.close();
    }
}

QSqlDatabase& Database::db()
{
    return m_db;
}

bool Database::createTables()
{
    QSqlQuery q(m_db);

    bool ok = true;

    ok &= q.exec(
        "CREATE TABLE IF NOT EXISTS users ("
        "id TEXT PRIMARY KEY, "
        "login TEXT UNIQUE NOT NULL, "
        "password_hash TEXT NOT NULL, "
        "created_at TEXT NOT NULL"
        ")"
    );

    ok &= q.exec(
        "CREATE TABLE IF NOT EXISTS models ("
        "id TEXT PRIMARY KEY, "
        "user_id TEXT NOT NULL, "
        "original_name TEXT NOT NULL, "
        "file_path TEXT NOT NULL, "
        "triangle_count INTEGER NOT NULL, "
        "dim_x_mm REAL NOT NULL, "
        "dim_y_mm REAL NOT NULL, "
        "dim_z_mm REAL NOT NULL, "
        "file_size_bytes INTEGER NOT NULL, "
        "status TEXT NOT NULL DEFAULT 'uploaded', "
        "uploaded_at TEXT NOT NULL, "
        "FOREIGN KEY(user_id) REFERENCES users(id)"
        ")"
    );

    ok &= q.exec(
        "CREATE TABLE IF NOT EXISTS jobs ("
        "id TEXT PRIMARY KEY, "
        "user_id TEXT NOT NULL, "
        "model_id TEXT NOT NULL, "
        "params_json TEXT NOT NULL, "
        "status TEXT NOT NULL DEFAULT 'queued', "
        "output_path TEXT, "
        "error_msg TEXT, "
        "created_at TEXT NOT NULL, "
        "finished_at TEXT, "
        "FOREIGN KEY(user_id) REFERENCES users(id), "
        "FOREIGN KEY(model_id) REFERENCES models(id)"
        ")"
    );

    ok &= q.exec(
        "CREATE TABLE IF NOT EXISTS printers ("
        "id TEXT PRIMARY KEY, "
        "user_id TEXT NOT NULL, "
        "name TEXT NOT NULL, "
        "resolution_x INTEGER NOT NULL, "
        "resolution_y INTEGER NOT NULL, "
        "pixel_size_microns INTEGER NOT NULL, "
        "FOREIGN KEY(user_id) REFERENCES users(id)"
        ")"
    );

    ok &= q.exec(
        "CREATE TABLE IF NOT EXISTS resins ("
        "id TEXT PRIMARY KEY, "
        "user_id TEXT NOT NULL, "
        "name TEXT NOT NULL, "
        "exposure_time_ms INTEGER NOT NULL, "
        "bottom_exposure_ms INTEGER NOT NULL, "
        "bottom_layers INTEGER NOT NULL, "
        "FOREIGN KEY(user_id) REFERENCES users(id)"
        ")"
    );

    return ok;
}

QString Database::hashPassword(const QString& password)
{
    QByteArray hash = QCryptographicHash::hash(
        password.toUtf8(),
        QCryptographicHash::Sha256
    );
    return QString(hash.toHex());
}

QString Database::generateId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}
