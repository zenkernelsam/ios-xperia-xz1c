// _clock_gettime @ 0x10052d1b8
// attributes: thunk
int __cdecl clock_gettime(clockid_t __clock_id, timespec *__tp)
{
  return _clock_gettime(__clock_id, __tp);
}
