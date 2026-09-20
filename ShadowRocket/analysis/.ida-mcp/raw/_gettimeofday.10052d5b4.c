// _gettimeofday @ 0x10052d5b4
// attributes: thunk
int __cdecl gettimeofday(timeval *a1, void *a2)
{
  return _gettimeofday(a1, a2);
}
