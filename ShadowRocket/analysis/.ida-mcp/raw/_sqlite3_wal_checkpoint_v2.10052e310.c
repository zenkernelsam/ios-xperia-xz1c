// _sqlite3_wal_checkpoint_v2 @ 0x10052e310
// attributes: thunk
int __cdecl sqlite3_wal_checkpoint_v2(sqlite3 *db, const char *zDb, int eMode, int *pnLog, int *pnCkpt)
{
  return _sqlite3_wal_checkpoint_v2(db, zDb, eMode, pnLog, pnCkpt);
}
