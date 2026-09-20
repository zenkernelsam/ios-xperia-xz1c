// -[DLWXHTTP2Socket wouldWriteBlock] @ 0x1000bde40
bool __cdecl -[DLWXHTTP2Socket wouldWriteBlock](DLWXHTTP2Socket *self, SEL a2)
{
  nghttp2_session *h2session; // x0

  h2session = self->h2session;
  return !h2session || (int)nghttp2_session_get_remote_window_size((__int64)h2session) < 1;
}
