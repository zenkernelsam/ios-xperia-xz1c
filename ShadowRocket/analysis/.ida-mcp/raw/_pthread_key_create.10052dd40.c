// _pthread_key_create @ 0x10052dd40
// attributes: thunk
int __cdecl pthread_key_create(pthread_key_t *a1, void (__cdecl *a2)(void *))
{
  return _pthread_key_create(a1, a2);
}
