// _SecRandomCopyBytes @ 0x10052ccf0
// attributes: thunk
int __cdecl SecRandomCopyBytes(SecRandomRef rnd, size_t count, void *bytes)
{
  return _SecRandomCopyBytes(rnd, count, bytes);
}
