// -[DLWBackend httpRequstWrap:] @ 0x1000ace70 size=0x64
void __cdecl -[DLWBackend httpRequstWrap:](DLWBackend *self, SEL a2, wa_buf_s *a3)
{
  DLWServer *v5; // x21
  id v6; // x22

  v5 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWServer randomHost](v5, "randomHost"));
  objc_release(v5);
  -[DLWBackend httpRequstWrap:host:](self, "httpRequstWrap:host:", a3, v6);
  objc_release(v6);
}