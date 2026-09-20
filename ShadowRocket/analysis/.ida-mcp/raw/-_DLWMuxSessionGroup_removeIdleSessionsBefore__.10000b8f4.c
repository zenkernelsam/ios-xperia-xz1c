// -[DLWMuxSessionGroup removeIdleSessionsBefore:] @ 0x10000b8f4 size=0x130
unsigned __int64 __cdecl -[DLWMuxSessionGroup removeIdleSessionsBefore:](DLWMuxSessionGroup *self, SEL a2, double a3)
{
  _QWORD *v4; // x0
  void *v5; // x19
  DLWMuxSession *session; // x0
  unsigned __int64 v7; // x20
  GCDLinkedMap *map; // x20
  _QWORD v10[4]; // [xsp+8h] [xbp-98h] BYREF
  id v11; // [xsp+28h] [xbp-78h]
  __int64 *v12; // [xsp+30h] [xbp-70h]
  __int64 v13; // [xsp+38h] [xbp-68h] BYREF
  __int64 *v14; // [xsp+40h] [xbp-60h]
  __int64 v15; // [xsp+48h] [xbp-58h]
  __int64 v16; // [xsp+50h] [xbp-50h]
  _QWORD v17[5]; // [xsp+58h] [xbp-48h] BYREF

  v17[0] = _NSConcreteStackBlock;
  v17[1] = 3221225472LL;
  v17[2] = sub_10000BA3C;
  v17[3] = &unk_100718730;
  *(double *)&v17[4] = a3;
  v4 = objc_retainBlock(v17);
  v5 = v4;
  if ( self->_isSingleMode )
  {
    if ( self->_session && ((unsigned int (__fastcall *)(_QWORD *))v4[2])(v4) )
    {
      -[DLWMuxSession invalidate](self->_session, "invalidate");
      session = self->_session;
      self->_session = 0;
      objc_release(session);
      v7 = 1;
    }
    else
    {
      v7 = 0;
    }
  }
  else
  {
    v13 = 0;
    v14 = &v13;
    v15 = 0x2020000000LL;
    v16 = 0;
    map = self->_map;
    v10[0] = _NSConcreteStackBlock;
    v10[1] = 3254779904LL;
    v10[2] = sub_10000BAA4;
    v10[3] = &unk_100718750;
    v11 = objc_retain(v4);
    v12 = &v13;
    -[GCDLinkedMap removeKeysAndObjectsUsingBlock:](map, "removeKeysAndObjectsUsingBlock:", v10);
    v7 = v14[3];
    objc_release(v11);
    _Block_object_dispose(&v13, 8);
  }
  objc_release(v5);
  return v7;
}