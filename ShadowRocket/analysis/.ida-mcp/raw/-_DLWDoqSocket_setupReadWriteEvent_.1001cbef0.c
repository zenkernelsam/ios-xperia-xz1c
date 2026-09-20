// -[DLWDoqSocket setupReadWriteEvent] @ 0x1001cbef0 size=0x254
void __cdecl -[DLWDoqSocket setupReadWriteEvent](DLWDoqSocket *self, SEL a2)
{
  DLWLogger *v3; // x20
  id v4; // x21
  uintptr_t socketFD; // x20
  OS_dispatch_queue *v6; // x21
  dispatch_source_t v7; // x20
  DLWDoqSocket *v8; // x20
  NSObject *v9; // x21
  DLWDoqSocket *v10; // x20
  NSObject *v11; // x21
  uintptr_t v12; // x19
  NSObject *v13; // x21
  dispatch_source_t v14; // x19
  NSObject *v15; // x19
  DLWDoqSocket *v16; // x20
  _QWORD v17[4]; // [xsp+10h] [xbp-90h] BYREF
  id v18; // [xsp+30h] [xbp-70h]
  _QWORD handler[4]; // [xsp+38h] [xbp-68h] BYREF
  id v20; // [xsp+58h] [xbp-48h]

  if ( byte_100804E10 == 1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v4 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket server](self, "server"));
    -[DLWLogger log:format:](v3, "log:format:", 3, CFSTR("dns over quic setup read write event => %@"), v4);
    objc_release(v4);
    objc_release(v3);
  }
  socketFD = self->socketFD;
  v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](self, "queue"));
  v7 = dispatch_source_create((dispatch_source_type_t)&_dispatch_source_type_read, socketFD, 0, (dispatch_queue_t)v6);
  -[DLWDoqSocket setReadSource:](self, "setReadSource:", v7);
  objc_release(v7);
  objc_release(v6);
  v8 = objc_retain(self);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket readSource](v8, "readSource"));
  handler[0] = _NSConcreteStackBlock;
  handler[1] = 3254779904LL;
  handler[2] = sub_1001CC144;
  handler[3] = &unk_100718448;
  v10 = objc_retain(v8);
  v20 = v10;
  dispatch_source_set_event_handler(v9, handler);
  objc_release(v9);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket readSource](v10, "readSource"));
  dispatch_resume(v11);
  objc_release(v11);
  v12 = self->socketFD;
  v13 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](v10, "queue"));
  v14 = dispatch_source_create((dispatch_source_type_t)&_dispatch_source_type_write, v12, 0, v13);
  -[DLWDoqSocket setWriteSource:](v10, "setWriteSource:", v14);
  objc_release(v14);
  objc_release(v13);
  v15 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket writeSource](v10, "writeSource"));
  v17[0] = _NSConcreteStackBlock;
  v17[1] = 3254779904LL;
  v17[2] = sub_1001CC1C8;
  v17[3] = &unk_100718448;
  v18 = v10;
  v16 = objc_retain(v10);
  dispatch_source_set_event_handler(v15, v17);
  objc_release(v15);
  v16->flags = v16->flags & 0xFFFFFFF1 | 0xC;
  objc_release(v18);
  objc_release(v20);
  objc_release(v16);
}