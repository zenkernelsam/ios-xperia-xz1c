// _nanosleep @ 0x10052d824
// attributes: thunk
int __cdecl nanosleep(const timespec *__rqtp, timespec *__rmtp)
{
  return _nanosleep(__rqtp, __rmtp);
}
