// _pthread_atfork @ 0x10052dd04
// attributes: thunk
int __cdecl pthread_atfork(void (*a1)(void), void (*a2)(void), void (*a3)(void))
{
  return _pthread_atfork(a1, a2, a3);
}
