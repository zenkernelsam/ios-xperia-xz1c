// -[DLWMkcpConnection updateDataTimer] @ 0x10044c488
void __cdecl -[DLWMkcpConnection updateDataTimer](DLWMkcpConnection *self, SEL a2)
{
  DLWMkcpConfig *v3; // x20
  __int64 v4; // x21
  dispatch_time_t v5; // x20
  OS_dispatch_source *v6; // x19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection config](self, "config"));
  v4 = 1000000LL * -[DLWMkcpConfig tti](v3, "tti");
  objc_release(v3);
  v5 = dispatch_time(0, v4);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection timer](self, "timer"));
  dispatch_source_set_timer((dispatch_source_t)v6, v5, v4, 0);
  objc_release(v6);
}
