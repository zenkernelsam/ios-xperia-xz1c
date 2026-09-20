// -[DLWMuxManager removeSession:] @ 0x10000c690 size=0x140
void __cdecl -[DLWMuxManager removeSession:](DLWMuxManager *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x21
  void *v6; // x21
  NSMutableDictionary *v7; // x20
  void *v8; // x21
  _QWORD v9[5]; // [xsp+0h] [xbp-90h] BYREF
  _QWORD v10[5]; // [xsp+28h] [xbp-68h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "streamIds"));
  v10[0] = _NSConcreteStackBlock;
  v10[1] = 3254779904LL;
  v10[2] = sub_10000C7D0;
  v10[3] = &unk_1007187D0;
  v10[4] = self;
  objc_msgSend(v5, "enumerateIndexesUsingBlock:", v10);
  objc_release(v5);
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "queueStreamIds"));
  v9[0] = _NSConcreteStackBlock;
  v9[1] = 3254779904LL;
  v9[2] = sub_10000C87C;
  v9[3] = &unk_1007187D0;
  v9[4] = self;
  objc_msgSend(v6, "enumerateIndexesUsingBlock:", v9);
  objc_release(v6);
  if ( (unsigned int)objc_msgSend(v4, "closeWait") )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWMuxManager closeWaitSessions](self, "closeWaitSessions"));
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "sessionId"));
    -[NSMutableDictionary setObject:forKeyedSubscript:](v7, "setObject:forKeyedSubscript:", v4, v8);
    objc_release(v8);
    objc_release(v7);
    objc_msgSend(v4, "requestSessionClose");
  }
  else
  {
    objc_msgSend(v4, "invalidate");
  }
  objc_release(v4);
}