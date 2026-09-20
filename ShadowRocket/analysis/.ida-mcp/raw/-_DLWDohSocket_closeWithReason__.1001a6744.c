// -[DLWDohSocket closeWithReason:] @ 0x1001a6744 size=0x198
void __cdecl -[DLWDohSocket closeWithReason:](DLWDohSocket *self, SEL a2, id a3)
{
  id v4; // x19
  DLWLogger *v5; // x21
  id v6; // x22
  DLWDNSSocketDelegate *v7; // x21
  DLWDNSSocketDelegate *v8; // x21
  DLWDohSocket *v9; // x0
  DLWDohSocket *v10; // x22
  OS_dispatch_queue *v11; // x20
  _QWORD block[4]; // [xsp+10h] [xbp-50h] BYREF
  id v13; // [xsp+30h] [xbp-30h]
  id v14; // [xsp+38h] [xbp-28h]

  v4 = objc_retain(a3);
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket server](self, "server"));
    -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("dns over https <%@> close reason => %@"), v6, v4);
    objc_release(v6);
    objc_release(v5);
  }
  -[DLWDohSocket cleanup](self, "cleanup");
  v7 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket delegate](self, "delegate"));
  objc_release(v7);
  if ( v7 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket delegate](self, "delegate"));
    if ( (self->flags & 0x10) != 0 )
      v9 = 0;
    else
      v9 = self;
    v10 = objc_retain(v9);
    if ( v8 )
    {
      v11 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](self, "queue"));
      block[0] = _NSConcreteStackBlock;
      block[1] = 3254779904LL;
      block[2] = sub_1001A68DC;
      block[3] = &unk_1007186A0;
      v13 = objc_retain(v8);
      v14 = objc_retain(v10);
      dispatch_async((dispatch_queue_t)v11, block);
      objc_release(v11);
      objc_release(v14);
      objc_release(v13);
    }
    objc_release(v10);
    objc_release(v8);
  }
  else
  {
    -[DLWDohSocket detachWeakReferences](self, "detachWeakReferences");
  }
  objc_release(v4);
}