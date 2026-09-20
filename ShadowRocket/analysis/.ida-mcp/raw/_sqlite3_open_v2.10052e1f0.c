// _sqlite3_open_v2 @ 0x10052e1f0
// attributes: thunk
int __cdecl sqlite3_open_v2(const char *filename, sqlite3 **ppDb, int flags, const char *zVfs)
{
  return _sqlite3_open_v2(filename, ppDb, flags, zVfs);
}
