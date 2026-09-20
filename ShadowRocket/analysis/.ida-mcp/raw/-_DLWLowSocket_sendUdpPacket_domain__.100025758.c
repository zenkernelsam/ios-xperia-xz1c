// -[DLWLowSocket sendUdpPacket:domain:] @ 0x100025758 size=0x218
void __cdecl -[DLWLowSocket sendUdpPacket:domain:](DLWLowSocket *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  void *v8; // x21
  _DWORD *v9; // x25
  NSData *v10; // x23
  GCDLRUCache *v11; // x26
  id v12; // x24
  OS_dispatch_queue *v13; // x25
  _QWORD v14[4]; // [xsp+0h] [xbp-80h] BYREF
  id v15; // [xsp+20h] [xbp-60h]
  id v16; // [xsp+28h] [xbp-58h]
  id v17; // [xsp+30h] [xbp-50h] BYREF
  id location; // [xsp+38h] [xbp-48h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v8 = objc_msgSend(v6, "mutableCopy");
  v9 = objc_msgSend(objc_retainAutorelease(v8), "mutableBytes");
  v9[3] = self->server_ip.addr;
  *((_WORD *)v9 + 13) = 0;
  *((_WORD *)v9 + 13) = sub_100021108(v9);
  if ( v7 )
  {
    v10 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v9 + 4, 4));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket route](self, "route"));
    v12 = objc_retainAutoreleasedReturnValue(-[GCDLRUCache objectForKey:](v11, "objectForKey:", v10));
    objc_release(v11);
    if ( v12 )
    {
      objc_msgSend(v12, "getBytes:length:", v9 + 4, 4);
      *((_WORD *)v9 + 5) = 0;
      *((_WORD *)v9 + 5) = sub_1000210C0(v9, *(_BYTE *)v9 & 0xF);
      -[DLWLowSocket sendRawPacket:](self, "sendRawPacket:", v8);
    }
    else
    {
      objc_initWeak(&location, self);
      v13 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](self, "queue"));
      v14[0] = _NSConcreteStackBlock;
      v14[1] = 3254779904LL;
      v14[2] = sub_100025994;
      v14[3] = &unk_100718FE0;
      objc_copyWeak(&v17, &location);
      v15 = objc_retain(v8);
      v16 = objc_retain(v10);
      -[DLWLowSocket lookup:type:queue:block:](self, "lookup:type:queue:block:", v7, 1, v13, v14);
      objc_release(v13);
      objc_release(v16);
      objc_release(v15);
      objc_destroyWeak(&v17);
      objc_destroyWeak(&location);
    }
    objc_release(v12);
    objc_release(v10);
  }
  else
  {
    *((_WORD *)v9 + 5) = 0;
    *((_WORD *)v9 + 5) = sub_1000210C0(v9, *(_BYTE *)v9 & 0xF);
    -[DLWLowSocket sendRawPacket:](self, "sendRawPacket:", v8);
  }
  objc_release(v8);
  objc_release(v7);
  objc_release(v6);
}