// -[DLWLogger _resetFileHandle] @ 0x1001569d4
void __cdecl -[DLWLogger _resetFileHandle](DLWLogger *self, SEL a2)
{
  OS_dispatch_source *notifySource; // x0
  OS_dispatch_source *v4; // x0
  FILE *currentFileHandle; // x0
  dispatch_time_t v6; // x0
  NSObject *queue; // x1
  _QWORD block[5]; // [xsp+8h] [xbp-38h] BYREF

  notifySource = self->_notifySource;
  if ( notifySource )
  {
    dispatch_source_cancel((dispatch_source_t)notifySource);
    v4 = self->_notifySource;
    self->_notifySource = 0;
    objc_release(v4);
  }
  currentFileHandle = self->_currentFileHandle;
  if ( currentFileHandle )
  {
    fclose(currentFileHandle);
    self->_currentFileHandle = 0;
  }
  if ( self->_enabled )
  {
    v6 = dispatch_time(0, 1000000000);
    queue = (NSObject *)self->_queue;
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_100156A78;
    block[3] = &unk_100718448;
    block[4] = self;
    dispatch_after(v6, queue, block);
  }
}
