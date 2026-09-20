// -[DLWMkcpSendingWorker processSegment:segment:rto:] @ 0x1004528e0
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWMkcpSendingWorker processSegment:segment:rto:](
        DLWMkcpSendingWorker *self,
        SEL a2,
        unsigned int a3,
        id a4,
        unsigned int a5)
{
  __int64 v5; // x22
  id v8; // x19
  unsigned int v9; // w23
  DLWMkcpConnection *v10; // x23
  void *v11; // x0
  void *v12; // x25
  unsigned __int8 v13; // w27
  __int64 v14; // x24
  __int64 v15; // x28
  void *i; // x20
  void *v17; // x26
  unsigned __int8 v18; // w0
  DLWMkcpSendingWindow *v19; // x23
  DLWMkcpRoundTripInfo *v20; // x21
  unsigned int v21; // [xsp+Ch] [xbp-124h]
  __int128 v22; // [xsp+10h] [xbp-120h] BYREF
  __int128 v23; // [xsp+20h] [xbp-110h]
  __int128 v24; // [xsp+30h] [xbp-100h]
  __int128 v25; // [xsp+40h] [xbp-F0h]
  _BYTE v26[128]; // [xsp+50h] [xbp-E0h] BYREF

  v5 = *(_QWORD *)&a5;
  v8 = objc_retain(a4);
  if ( !-[DLWMkcpSendingWorker closed](self, "closed") )
  {
    v9 = -[DLWMkcpSendingWorker remoteNextNumber](self, "remoteNextNumber");
    if ( v9 < (unsigned int)objc_msgSend(v8, "receivingWindow") )
      -[DLWMkcpSendingWorker setRemoteNextNumber:](self, "setRemoteNextNumber:", objc_msgSend(v8, "receivingWindow"));
    -[DLWMkcpSendingWorker processReceivingNextWithoutLock:](
      self,
      "processReceivingNextWithoutLock:",
      objc_msgSend(v8, "receivingNext"));
    if ( ((unsigned int)objc_msgSend(v8, "isEmpty") & 1) == 0 )
    {
      v24 = 0u;
      v25 = 0u;
      v22 = 0u;
      v23 = 0u;
      v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "numberList"));
      v11 = -[DLWMkcpConnection countByEnumeratingWithState:objects:count:](
              v10,
              "countByEnumeratingWithState:objects:count:",
              &v22,
              v26,
              16);
      if ( !v11 )
      {
LABEL_20:
        objc_release(v10);
        goto LABEL_21;
      }
      v12 = v11;
      v21 = a3;
      v13 = 0;
      LODWORD(v14) = 0;
      v15 = *(_QWORD *)v23;
      do
      {
        for ( i = 0; i != v12; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v23 != v15 )
            objc_enumerationMutation(v10);
          v17 = objc_msgSend(*(id *)(*((_QWORD *)&v22 + 1) + 8LL * (_QWORD)i), "unsignedIntValue");
          v18 = -[DLWMkcpSendingWorker processAck:](self, "processAck:", v17);
          if ( (unsigned int)v14 < (unsigned int)v17 )
            v13 = v18;
          if ( (unsigned int)v14 <= (unsigned int)v17 )
            v14 = (unsigned int)v17;
          else
            v14 = (unsigned int)v14;
        }
        v12 = -[DLWMkcpConnection countByEnumeratingWithState:objects:count:](
                v10,
                "countByEnumeratingWithState:objects:count:",
                &v22,
                v26,
                16);
      }
      while ( v12 );
      objc_release(v10);
      if ( (v13 & 1) != 0 )
      {
        v19 = objc_retainAutoreleasedReturnValue(-[DLWMkcpSendingWorker window](self, "window"));
        -[DLWMkcpSendingWindow handleFastAck:rto:](v19, "handleFastAck:rto:", v14, v5);
        objc_release(v19);
        if ( (v21 - (unsigned int)objc_msgSend(v8, "timestamp")) >> 4 <= 0x270 )
        {
          v10 = objc_retainAutoreleasedReturnValue(-[DLWMkcpSendingWorker conn](self, "conn"));
          v20 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection roundTrip](v10, "roundTrip"));
          -[DLWMkcpRoundTripInfo update:current:](
            v20,
            "update:current:",
            v21 - (unsigned int)objc_msgSend(v8, "timestamp"),
            v21);
          objc_release(v20);
          goto LABEL_20;
        }
      }
    }
  }
LABEL_21:
  objc_release(v8);
}
