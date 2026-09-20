// -[DLWMieruSession sendCloseResponseForSessionId:seq:] @ 0x10009ffe4 size=0x16c
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWMieruSession sendCloseResponseForSessionId:seq:](
        DLWMieruSession *self,
        SEL a2,
        unsigned int a3,
        unsigned int a4)
{
  __int64 v4; // x23
  void *v5; // x22
  NSMutableDictionary *v7; // x21
  NSNumber *v8; // x24
  void *v9; // x20
  __int64 v10; // x1
  void *v11; // x21
  void *v12; // x22
  NSData *v13; // x22
  NSData *v14; // x23

  v4 = *(_QWORD *)&a4;
  v5 = *(void **)&a3;
  v7 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession protocolStreams](self, "protocolStreams"));
  v8 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v5));
  v9 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v7, "objectForKeyedSubscript:", v8));
  objc_release(v8);
  objc_release(v7);
  v11 = (void *)objc_opt_new(&OBJC_CLASS___DLWMieruSegment, v10);
  objc_msgSend(v11, "setProtocolType:", 5);
  objc_msgSend(v11, "setSessionId:", v5);
  if ( v9 )
  {
    v12 = objc_msgSend(v9, "nextSendSeq");
    objc_msgSend(v9, "setNextSendSeq:", (unsigned int)((_DWORD)v12 + 1));
    objc_msgSend(v11, "setSeq:", v12);
    v13 = objc_retainAutoreleasedReturnValue(+[NSData data](&OBJC_CLASS___NSData, "data"));
    objc_msgSend(v11, "setPayload:", v13);
    objc_release(v13);
    v5 = objc_msgSend(v9, "streamId");
  }
  else
  {
    objc_msgSend(v11, "setSeq:", v4);
    v14 = objc_retainAutoreleasedReturnValue(+[NSData data](&OBJC_CLASS___NSData, "data"));
    objc_msgSend(v11, "setPayload:", v14);
    objc_release(v14);
  }
  -[DLWMieruSession enqueueSegment:streamId:](self, "enqueueSegment:streamId:", v11, v5);
  -[DLWMieruSession maybeDequeueWrite](self, "maybeDequeueWrite");
  objc_release(v11);
  objc_release(v9);
}