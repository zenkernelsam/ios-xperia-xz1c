// -[DLWIcmpTunnel setup6] @ 0x100046888 size=0x148
void __cdecl -[DLWIcmpTunnel setup6](DLWIcmpTunnel *self, SEL a2)
{
  uintptr_t v3; // x20
  OS_dispatch_queue *v4; // x21
  dispatch_source_t v5; // x20
  OS_dispatch_source *v6; // x20
  OS_dispatch_source *v7; // x19
  void **v8; // [xsp+0h] [xbp-50h] BYREF
  __int64 v9; // [xsp+8h] [xbp-48h]
  __int64 (__fastcall *v10)(); // [xsp+10h] [xbp-40h]
  void *v11; // [xsp+18h] [xbp-38h]
  id v12; // [xsp+20h] [xbp-30h] BYREF
  id location; // [xsp+28h] [xbp-28h] BYREF

  -[DLWIcmpTunnel setSocketFD6:](self, "setSocketFD6:", -[DLWIcmpTunnel createSocket:](self, "createSocket:", 30));
  if ( -[DLWIcmpTunnel socketFD6](self, "socketFD6") != -1 )
  {
    v3 = -[DLWIcmpTunnel socketFD6](self, "socketFD6");
    v4 = objc_retainAutoreleasedReturnValue(-[DLWIcmpTunnel queue](self, "queue"));
    v5 = dispatch_source_create((dispatch_source_type_t)&_dispatch_source_type_read, v3, 0, (dispatch_queue_t)v4);
    -[DLWIcmpTunnel setSource6:](self, "setSource6:", v5);
    objc_release(v5);
    objc_release(v4);
    objc_initWeak(&location, self);
    v6 = objc_retainAutoreleasedReturnValue(-[DLWIcmpTunnel source6](self, "source6"));
    v8 = _NSConcreteStackBlock;
    v9 = 3254779904LL;
    v10 = sub_1000469F4;
    v11 = &unk_100718478;
    objc_copyWeak(&v12, &location);
    dispatch_source_set_event_handler((dispatch_source_t)v6, &v8);
    objc_release(v6);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWIcmpTunnel source6](self, "source6", v8, v9, v10, v11));
    dispatch_resume((dispatch_object_t)v7);
    objc_release(v7);
    objc_destroyWeak(&v12);
    objc_destroyWeak(&location);
  }
}