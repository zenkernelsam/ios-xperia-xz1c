// -[DLWRoutingManager softReload] @ 0x10014a81c
void __cdecl -[DLWRoutingManager softReload](DLWRoutingManager *self, SEL a2)
{
  DLWLogger *v3; // x20
  _QWORD *v4; // x20
  OS_dispatch_queue *v5; // x19
  _QWORD v6[5]; // [xsp+8h] [xbp-38h] BYREF

  if ( byte_100804E10 == 1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v3, "log:format:", 3, CFSTR("route manager soft reload"));
    objc_release(v3);
  }
  v6[0] = _NSConcreteStackBlock;
  v6[1] = 3254779904LL;
  v6[2] = sub_10014A908;
  v6[3] = &unk_100718448;
  v6[4] = self;
  v4 = objc_retainBlock(v6);
  if ( dispatch_get_specific(self->IsOnTargetQueueKey) )
  {
    ((void (__fastcall *)(_QWORD *))v4[2])(v4);
  }
  else
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager queue](self, "queue"));
    dispatch_sync((dispatch_queue_t)v5, v4);
    objc_release(v5);
  }
  objc_release(v4);
}
