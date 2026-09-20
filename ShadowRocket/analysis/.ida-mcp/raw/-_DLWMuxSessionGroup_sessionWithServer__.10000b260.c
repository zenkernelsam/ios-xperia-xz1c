// -[DLWMuxSessionGroup sessionWithServer:] @ 0x10000b260 size=0x260
id __cdecl -[DLWMuxSessionGroup sessionWithServer:](DLWMuxSessionGroup *self, SEL a2, id a3)
{
  id v4; // x19
  DLWMuxSession *session; // x0
  void *v6; // x21
  DLWServer *v7; // x22
  NSDate *v8; // x23
  unsigned __int8 v9; // w24
  DLWMuxSession *v10; // x20
  GCDLinkedMap *map; // x21
  DLWLogger *v12; // x21
  NSString *v13; // x22
  id v14; // x21
  DLWMuxSession *v15; // x0
  _QWORD v17[5]; // [xsp+10h] [xbp-D0h] BYREF
  id v18; // [xsp+38h] [xbp-A8h]
  _QWORD *v19; // [xsp+40h] [xbp-A0h]
  __int64 *v20; // [xsp+48h] [xbp-98h]
  _QWORD v21[5]; // [xsp+50h] [xbp-90h] BYREF
  id WeakRetained; // [xsp+78h] [xbp-68h]
  __int64 v23; // [xsp+80h] [xbp-60h] BYREF
  __int64 *v24; // [xsp+88h] [xbp-58h]
  __int64 v25; // [xsp+90h] [xbp-50h]
  __int64 (__fastcall *v26)(); // [xsp+98h] [xbp-48h]
  __int64 (__fastcall *v27)(); // [xsp+A0h] [xbp-40h]
  id v28; // [xsp+A8h] [xbp-38h]

  v4 = objc_retain(a3);
  if ( !self->_isSingleMode )
  {
    if ( -[GCDLinkedMap count](self->_map, "count") )
    {
      v23 = 0;
      v24 = &v23;
      v25 = 0x3032000000LL;
      v26 = sub_10000B4E4;
      v27 = sub_10000B4F4;
      v28 = 0;
      v21[0] = 0;
      v21[1] = v21;
      v21[2] = 0x3032000000LL;
      v21[3] = sub_10000B4E4;
      v21[4] = sub_10000B4F4;
      WeakRetained = objc_loadWeakRetained((id *)&self->_manager);
      map = self->_map;
      v17[0] = _NSConcreteStackBlock;
      v17[1] = 3254779904LL;
      v17[2] = sub_10000B4FC;
      v17[3] = &unk_100718700;
      v17[4] = self;
      v18 = objc_retain(v4);
      v19 = v21;
      v20 = &v23;
      -[GCDLinkedMap removeKeysAndObjectsUsingBlock:](map, "removeKeysAndObjectsUsingBlock:", v17);
      v10 = (DLWMuxSession *)objc_retain((id)v24[5]);
      objc_release(v18);
      _Block_object_dispose(v21, 8);
      objc_release(WeakRetained);
      _Block_object_dispose(&v23, 8);
      objc_release(v28);
      goto LABEL_12;
    }
LABEL_11:
    v10 = 0;
    goto LABEL_12;
  }
  session = self->_session;
  if ( !session )
    goto LABEL_11;
  if ( -[DLWMuxSession shouldRemove](session, "shouldRemove")
    || (v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "updated")),
        v7 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self->_session, "server")),
        v8 = objc_retainAutoreleasedReturnValue(-[DLWServer updated](v7, "updated")),
        v9 = (unsigned __int8)objc_msgSend(v6, "isEqualToDate:", v8),
        objc_release(v8),
        objc_release(v7),
        objc_release(v6),
        (v9 & 1) == 0) )
  {
    if ( byte_100804E10 == 1 )
    {
      v12 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v13 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self->_session, "sessionId"));
      -[DLWLogger log:format:](
        v12,
        "log:format:",
        3,
        CFSTR("mux session group remove expired session <%@> group <%u>"),
        v13,
        -[DLWMuxSession groupId](self->_session, "groupId"));
      objc_release(v13);
      objc_release(v12);
    }
    v14 = objc_loadWeakRetained((id *)&self->_manager);
    objc_msgSend(v14, "removeSession:", self->_session);
    objc_release(v14);
    v15 = self->_session;
    self->_session = 0;
    objc_release(v15);
    goto LABEL_11;
  }
  v10 = objc_retain(self->_session);
LABEL_12:
  objc_release(v4);
  return objc_autoreleaseReturnValue(v10);
}