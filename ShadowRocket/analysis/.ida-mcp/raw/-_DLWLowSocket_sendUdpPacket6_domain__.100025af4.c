// -[DLWLowSocket sendUdpPacket6:domain:] @ 0x100025af4 size=0x1e8
void __cdecl -[DLWLowSocket sendUdpPacket6:domain:](DLWLowSocket *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  void *v8; // x21
  char *v9; // x0
  char *v10; // x25
  NSData *v11; // x23
  GCDLRUCache *v12; // x26
  id v13; // x24
  OS_dispatch_queue *v14; // x26
  _QWORD v15[4]; // [xsp+8h] [xbp-98h] BYREF
  id v16; // [xsp+28h] [xbp-78h]
  id v17; // [xsp+30h] [xbp-70h]
  id v18[2]; // [xsp+38h] [xbp-68h] BYREF
  id location; // [xsp+48h] [xbp-58h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v8 = objc_msgSend(v6, "mutableCopy");
  v9 = (char *)objc_msgSend(objc_retainAutorelease(v8), "mutableBytes");
  *(ip6_addr_packed *)(v9 + 8) = self->server_ip6;
  if ( v7 )
  {
    v10 = v9;
    v11 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v9 + 24, 16));
    v12 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket route](self, "route"));
    v13 = objc_retainAutoreleasedReturnValue(-[GCDLRUCache objectForKey:](v12, "objectForKey:", v11));
    objc_release(v12);
    if ( v13 )
    {
      objc_msgSend(v13, "getBytes:length:", v10 + 24, 16);
      -[DLWLowSocket sendRawPacket:](self, "sendRawPacket:", v8);
    }
    else
    {
      objc_initWeak(&location, self);
      v14 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](self, "queue"));
      v15[0] = _NSConcreteStackBlock;
      v15[1] = 3254779904LL;
      v15[2] = sub_100025D00;
      v15[3] = &unk_100719010;
      objc_copyWeak(v18, &location);
      v16 = objc_retain(v8);
      v18[1] = v10;
      v17 = objc_retain(v11);
      -[DLWLowSocket lookup:type:queue:block:](self, "lookup:type:queue:block:", v7, 2, v14, v15);
      objc_release(v14);
      objc_release(v17);
      objc_release(v16);
      objc_destroyWeak(v18);
      objc_destroyWeak(&location);
    }
    objc_release(v13);
    objc_release(v11);
  }
  else
  {
    -[DLWLowSocket sendRawPacket:](self, "sendRawPacket:", v8);
  }
  objc_release(v8);
  objc_release(v7);
  objc_release(v6);
}