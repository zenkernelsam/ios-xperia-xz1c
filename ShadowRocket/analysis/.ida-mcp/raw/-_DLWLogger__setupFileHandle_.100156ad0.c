// -[DLWLogger _setupFileHandle] @ 0x100156ad0
void __cdecl -[DLWLogger _setupFileHandle](DLWLogger *self, SEL a2)
{
  FILE *currentFileHandle; // x0
  OS_dispatch_source *notifySource; // x0
  OS_dispatch_source *v5; // x0
  NSString *logFilePath; // x0
  FILE *v7; // x0
  int v8; // w21
  OS_dispatch_queue *v9; // x20
  OS_dispatch_source *v10; // x0
  OS_dispatch_source *v11; // x8
  OS_dispatch_source *v12; // x20
  NSString *v13; // x19
  int *v14; // x0
  char *v15; // x0
  _QWORD handler[4]; // [xsp+10h] [xbp-50h] BYREF
  id v17; // [xsp+30h] [xbp-30h] BYREF
  id location; // [xsp+38h] [xbp-28h] BYREF

  objc_initWeak(&location, self);
  currentFileHandle = self->_currentFileHandle;
  if ( currentFileHandle )
  {
    fclose(currentFileHandle);
    self->_currentFileHandle = 0;
  }
  notifySource = self->_notifySource;
  if ( notifySource )
  {
    dispatch_source_cancel((dispatch_source_t)notifySource);
    v5 = self->_notifySource;
    self->_notifySource = 0;
    objc_release(v5);
  }
  logFilePath = self->_logFilePath;
  if ( logFilePath )
  {
    v7 = fopen(-[NSString fileSystemRepresentation](logFilePath, "fileSystemRepresentation"), "w");
    self->_currentFileHandle = v7;
    if ( v7 )
    {
      v8 = fileno(v7);
      v9 = objc_retainAutoreleasedReturnValue(-[DLWLogger queue](self, "queue"));
      v10 = (OS_dispatch_source *)dispatch_source_create(
                                    (dispatch_source_type_t)&_dispatch_source_type_vnode,
                                    v8,
                                    1u,
                                    (dispatch_queue_t)v9);
      v11 = self->_notifySource;
      self->_notifySource = v10;
      objc_release(v11);
      objc_release(v9);
      v12 = self->_notifySource;
      if ( v12 )
      {
        handler[0] = _NSConcreteStackBlock;
        handler[1] = 3254779904LL;
        handler[2] = sub_100156C5C;
        handler[3] = &unk_100718478;
        objc_copyWeak(&v17, &location);
        dispatch_source_set_event_handler((dispatch_source_t)v12, handler);
        dispatch_resume((dispatch_object_t)self->_notifySource);
        objc_destroyWeak(&v17);
      }
      else
      {
        NSLog(&CFSTR("DLWLogger: Failed to create vnode source for log file.").isa);
        fclose(self->_currentFileHandle);
        self->_currentFileHandle = 0;
      }
    }
    else
    {
      v13 = self->_logFilePath;
      v14 = __error();
      v15 = strerror(*v14);
      NSLog(&CFSTR("DLWLogger: Failed to open log file at %@: %s").isa, v13, v15);
    }
  }
  objc_destroyWeak(&location);
}
