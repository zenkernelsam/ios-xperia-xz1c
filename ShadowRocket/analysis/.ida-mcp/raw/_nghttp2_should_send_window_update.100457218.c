// _nghttp2_should_send_window_update @ 0x100457218
bool __fastcall nghttp2_should_send_window_update(int a1, int a2)
{
  return a2 >= 1 && a2 >= a1 / 2;
}
