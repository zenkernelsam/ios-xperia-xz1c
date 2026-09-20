// -[DLWHTTP2Session wouldWriteBlock] @ 0x1000fe6b0 size=0x34
bool __cdecl -[DLWHTTP2Session wouldWriteBlock](DLWHTTP2Session *self, SEL a2)
{
  nghttp2_session *session; // x0

  session = self->session;
  return !session || (int)nghttp2_session_get_remote_window_size(session, a2) < 1;
}