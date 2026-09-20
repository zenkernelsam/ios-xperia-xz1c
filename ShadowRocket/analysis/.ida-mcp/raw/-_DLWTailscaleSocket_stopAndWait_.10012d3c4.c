// -[DLWTailscaleSocket stopAndWait] @ 0x10012d3c4
void __cdecl -[DLWTailscaleSocket stopAndWait](DLWTailscaleSocket *self, SEL a2)
{
  DLWLogger *v3; // x20
  NSString *v4; // x21
  OS_dispatch_queue *v5; // x20
  _QWORD block[5]; // [xsp+8h] [xbp-48h] BYREF

  if ( byte_100804E10 == 1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v4 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
    -[DLWLogger log:format:](v3, "log:format:", 3, CFSTR("tailscale <%@> stop"), v4);
    objc_release(v4);
    objc_release(v3);
  }
  if ( dispatch_get_specific(self->super.IsOnTargetQueueKey) )
  {
    -[DLWTailscaleSocket cleanup](self, "cleanup");
  }
  else
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](self, "queue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_10012D4DC;
    block[3] = &unk_100718448;
    block[4] = self;
    dispatch_sync((dispatch_queue_t)v5, block);
    objc_release(v5);
  }
}
