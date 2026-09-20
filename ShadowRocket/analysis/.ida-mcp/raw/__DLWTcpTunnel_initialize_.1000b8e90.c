// +[DLWTcpTunnel initialize] @ 0x1000b8e90 size=0xac
void __cdecl +[DLWTcpTunnel initialize](id a1, SEL a2)
{
  __int64 v2; // x0
  NSObject *v3; // x19
  dispatch_source_t v4; // x0
  void *v5; // x8

  if ( (id)objc_opt_class(&OBJC_CLASS___DLWTcpTunnel) == a1 )
  {
    v2 = lwip_init();
    v3 = (NSObject *)objc_retainAutoreleasedReturnValue((id)sub_1000B81E8(v2));
    v4 = dispatch_source_create((dispatch_source_type_t)&_dispatch_source_type_timer, 0, 0, v3);
    v5 = (void *)qword_100801580;
    qword_100801580 = (__int64)v4;
    objc_release(v5);
    objc_release(v3);
    dispatch_source_set_timer((dispatch_source_t)qword_100801580, 0xFFFFFFFFFFFFFFFFLL, 0xFFFFFFFFFFFFFFFFLL, 0);
    sys_tcp_timer(sub_1000B8F3C, qword_100801580);
    dispatch_resume((dispatch_object_t)qword_100801580);
  }
}