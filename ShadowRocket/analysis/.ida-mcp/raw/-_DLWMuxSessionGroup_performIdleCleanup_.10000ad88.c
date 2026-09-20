// -[DLWMuxSessionGroup performIdleCleanup] @ 0x10000ad88 size=0x19c
void __cdecl -[DLWMuxSessionGroup performIdleCleanup](DLWMuxSessionGroup *self, SEL a2)
{
  DLWMuxSession *session; // x0
  DLWLogger *v4; // x20
  NSString *v5; // x21
  id WeakRetained; // x20
  DLWMuxSession *v7; // x0
  CFAbsoluteTime v8; // d8
  id v9; // x0
  GCDLinkedMap *map; // x20
  id v11; // x19
  _QWORD v12[5]; // [xsp+10h] [xbp-90h] BYREF
  id v13; // [xsp+38h] [xbp-68h]
  _QWORD *v14; // [xsp+40h] [xbp-60h]
  CFAbsoluteTime v15; // [xsp+48h] [xbp-58h]
  _QWORD v16[4]; // [xsp+50h] [xbp-50h] BYREF

  if ( self->_isSingleMode )
  {
    session = self->_session;
    if ( session && -[DLWMuxSession shouldRemove](session, "shouldRemove") )
    {
      if ( byte_100804E10 == 1 )
      {
        v4 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v5 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self->_session, "sessionId"));
        -[DLWLogger log:format:](v4, "log:format:", 3, CFSTR("mux session group cleanup single session <%@>"), v5);
        objc_release(v5);
        objc_release(v4);
      }
      WeakRetained = objc_loadWeakRetained((id *)&self->_manager);
      objc_msgSend(WeakRetained, "removeSession:", self->_session);
      objc_release(WeakRetained);
      v7 = self->_session;
      self->_session = 0;
      objc_release(v7);
    }
  }
  else if ( -[GCDLinkedMap count](self->_map, "count") )
  {
    v8 = CFAbsoluteTimeGetCurrent() - self->_idleSessionTimeout;
    v16[0] = 0;
    v16[1] = v16;
    v16[2] = 0x2020000000LL;
    v16[3] = 0;
    v9 = objc_loadWeakRetained((id *)&self->_manager);
    map = self->_map;
    v12[0] = _NSConcreteStackBlock;
    v12[1] = 3254779904LL;
    v12[2] = sub_10000AF3C;
    v12[3] = &unk_1007186D0;
    v15 = v8;
    v14 = v16;
    v12[4] = self;
    v11 = objc_retain(v9);
    v13 = v11;
    -[GCDLinkedMap removeKeysAndObjectsUsingBlock:](map, "removeKeysAndObjectsUsingBlock:", v12);
    objc_release(v13);
    objc_release(v11);
    _Block_object_dispose(v16, 8);
  }
}