// -[DLWUdpSocket updateIdle] @ 0x10001f080
void __cdecl -[DLWUdpSocket updateIdle](DLWUdpSocket *self, SEL a2)
{
  OS_dispatch_source *v3; // x20
  double v4; // d0
  dispatch_time_t v5; // x20
  OS_dispatch_source *v6; // x19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket timer](self, "timer"));
  objc_release(v3);
  if ( v3 )
  {
    -[DLWUdpSocket timeout](self, "timeout");
    v5 = dispatch_time(0, (__int64)(v4 * 1000000000.0));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket timer](self, "timer"));
    dispatch_source_set_timer((dispatch_source_t)v6, v5, 0xFFFFFFFFFFFFFFFFLL, 0x3B9ACA00u);
    objc_release(v6);
  }
}
