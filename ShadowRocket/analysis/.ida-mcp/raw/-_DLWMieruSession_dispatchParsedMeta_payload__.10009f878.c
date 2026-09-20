// -[DLWMieruSession dispatchParsedMeta:payload:] @ 0x10009f878 size=0x240
void __cdecl -[DLWMieruSession dispatchParsedMeta:payload:](
        DLWMieruSession *self,
        SEL a2,
        $993F955CB88D8405B38E71BDEEC0F076 *a3,
        id a4)
{
  id v6; // x19
  NSMutableDictionary *v7; // x23
  NSNumber *v8; // x24
  void *v9; // x21
  int var2; // w8
  unsigned int v11; // w8
  unsigned int v12; // w24
  unsigned int v13; // w0
  unsigned int v14; // w23
  unsigned int var4; // w23
  __int128 v16; // [xsp+0h] [xbp-70h] BYREF
  __int64 v17; // [xsp+10h] [xbp-60h]
  objc_super v18; // [xsp+20h] [xbp-50h] BYREF
  objc_super v19; // [xsp+30h] [xbp-40h] BYREF

  v6 = objc_retain(a4);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession protocolStreams](self, "protocolStreams"));
  v8 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", a3->var3));
  v9 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v7, "objectForKeyedSubscript:", v8));
  objc_release(v8);
  objc_release(v7);
  if ( v9 )
  {
    var2 = a3->var2;
    if ( var2 == 9 || var2 == 7 )
      -[DLWMieruSession ackSentPacketsForStream:upToSeq:](self, "ackSentPacketsForStream:upToSeq:", v9, a3->var5);
  }
  v11 = a3->var2;
  if ( v11 <= 4 )
  {
    if ( v11 != 3 )
    {
      if ( v11 == 4 )
      {
        -[DLWMieruSession sendCloseResponseForSessionId:seq:](
          self,
          "sendCloseResponseForSessionId:seq:",
          a3->var3,
          a3->var4);
LABEL_16:
        -[DLWMieruSession finishProtocolSessionWithId:](self, "finishProtocolSessionWithId:", a3->var3);
        goto LABEL_24;
      }
      goto LABEL_24;
    }
    if ( !v9 )
      goto LABEL_24;
    -[DLWMieruSession removeOpenSessionRequestFromSendBuffer:](self, "removeOpenSessionRequestFromSendBuffer:", v9);
    var4 = a3->var4;
    if ( var4 == (unsigned int)objc_msgSend(v9, "nextRecvSeq") )
    {
      objc_msgSend(v9, "setNextRecvSeq:", a3->var4 + 1);
      if ( objc_msgSend(v6, "length") )
      {
        v19.receiver = self;
        v19.super_class = (Class)&OBJC_CLASS___DLWMieruSession;
        -[DLWMuxWindowSession notifyDidReceiveData:streamId:](
          &v19,
          "notifyDidReceiveData:streamId:",
          v6,
          objc_msgSend(v9, "streamId"));
      }
    }
LABEL_23:
    -[DLWMieruSession sendAckForStream:](self, "sendAckForStream:", v9);
    goto LABEL_24;
  }
  if ( v11 == 5 )
    goto LABEL_16;
  if ( v11 == 7 && v9 )
  {
    v12 = a3->var4;
    v13 = (unsigned int)objc_msgSend(v9, "nextRecvSeq");
    v14 = a3->var4;
    if ( v12 == v13 )
    {
      objc_msgSend(v9, "setNextRecvSeq:", v14 + 1);
      if ( objc_msgSend(v6, "length") )
      {
        v18.receiver = self;
        v18.super_class = (Class)&OBJC_CLASS___DLWMieruSession;
        -[DLWMuxWindowSession notifyDidReceiveData:streamId:](
          &v18,
          "notifyDidReceiveData:streamId:",
          v6,
          objc_msgSend(v9, "streamId"));
      }
      -[DLWMieruSession deliverBufferedPacketsForStream:](self, "deliverBufferedPacketsForStream:", v9);
    }
    else if ( v14 > (unsigned int)objc_msgSend(v9, "nextRecvSeq") )
    {
      v16 = *(_OWORD *)&a3->var0;
      v17 = *(_QWORD *)&a3->var6;
      -[DLWMieruSession bufferReceivedMeta:payload:stream:](self, "bufferReceivedMeta:payload:stream:", &v16, v6, v9);
    }
    goto LABEL_23;
  }
LABEL_24:
  objc_release(v9);
  objc_release(v6);
}