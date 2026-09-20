// -[DLWDoqSocket closeWithReason:] @ 0x1001cd980 size=0x1b4
void __cdecl -[DLWDoqSocket closeWithReason:](DLWDoqSocket *self, SEL a2, id a3)
{
  __CFString *v4; // x19
  DLWLogger *v5; // x21
  id v6; // x0
  void *v7; // x22
  const __CFString *v8; // x8
  DLWDNSSocketDelegate *v9; // x21
  DLWDNSSocketDelegate *v10; // x21
  DLWDoqSocket *v11; // x0
  DLWDoqSocket *v12; // x22
  OS_dispatch_queue *v13; // x20
  _QWORD block[4]; // [xsp+10h] [xbp-50h] BYREF
  id v15; // [xsp+30h] [xbp-30h]
  id v16; // [xsp+38h] [xbp-28h]

  v4 = (__CFString *)objc_retain(a3);
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket server](self, "server"));
    v7 = v6;
    v8 = CFSTR("dealloc");
    if ( v4 )
      v8 = v4;
    -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("dns over quic close %@ reason => %@"), v6, v8);
    objc_release(v7);
    objc_release(v5);
  }
  self->flags |= 0x80u;
  -[DLWDoqSocket cleanup](self, "cleanup");
  v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket delegate](self, "delegate"));
  objc_release(v9);
  if ( v9 )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket delegate](self, "delegate"));
    if ( (self->flags & 0x200) != 0 )
      v11 = 0;
    else
      v11 = self;
    v12 = objc_retain(v11);
    if ( v10 )
    {
      v13 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](self, "queue"));
      block[0] = _NSConcreteStackBlock;
      block[1] = 3254779904LL;
      block[2] = sub_1001CDB34;
      block[3] = &unk_1007186A0;
      v15 = objc_retain(v10);
      v16 = objc_retain(v12);
      dispatch_async((dispatch_queue_t)v13, block);
      objc_release(v13);
      objc_release(v16);
      objc_release(v15);
    }
    objc_release(v12);
    objc_release(v10);
  }
  else
  {
    -[DLWDoqSocket detachWeakReferences](self, "detachWeakReferences");
  }
  objc_release(v4);
}