// _poll @ 0x10052dcbc
// attributes: thunk
int __cdecl poll(pollfd *a1, nfds_t a2, int a3)
{
  return _poll(a1, a2, a3);
}
