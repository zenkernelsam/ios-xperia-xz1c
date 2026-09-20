// -[DLWMkcpConnection inputSegments:] @ 0x10044dde0
void __cdecl -[DLWMkcpConnection inputSegments:](DLWMkcpConnection *self, SEL a2, id a3)
{
  id v4; // x20
  __int64 v5; // x23
  id v6; // x20
  void *v7; // x0
  void *v8; // x24
  NSMutableData *v9; // x22
  __int64 v10; // x19
  void *i; // x25
  void *v12; // x26
  unsigned int v13; // w27
  DLWMkcpSendingWorker *v14; // x26
  DLWMkcpReceivingWorker *v15; // x27
  DLWMkcpReceivingWorker *v16; // x27
  DLWMkcpSendingWorker *v17; // x28
  NSError *v18; // x28
  DLWMkcpSendingWorker *v19; // x27
  DLWMkcpReceivingWorker *v20; // x27
  OS_dispatch_queue *v21; // x23
  DLWMkcpConnectionDelegate *v22; // [xsp+8h] [xbp-178h]
  _QWORD block[4]; // [xsp+18h] [xbp-168h] BYREF
  id v24; // [xsp+38h] [xbp-148h]
  DLWMkcpConnection *v25; // [xsp+40h] [xbp-140h]
  id v26; // [xsp+48h] [xbp-138h]
  __int128 v27; // [xsp+50h] [xbp-130h] BYREF
  __int128 v28; // [xsp+60h] [xbp-120h]
  __int128 v29; // [xsp+70h] [xbp-110h]
  __int128 v30; // [xsp+80h] [xbp-100h]
  NSErrorUserInfoKey v31; // [xsp+90h] [xbp-F0h] BYREF
  const __CFString *v32; // [xsp+98h] [xbp-E8h] BYREF
  _BYTE v33[128]; // [xsp+A0h] [xbp-E0h] BYREF

  v4 = objc_retain(a3);
  v5 = -[DLWMkcpConnection elapsed](self, "elapsed");
  -[DLWMkcpConnection setLastIncomingTime:](self, "setLastIncomingTime:", v5);
  v22 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection delegate](self, "delegate"));
  v27 = 0u;
  v28 = 0u;
  v29 = 0u;
  v30 = 0u;
  v6 = objc_retain(v4);
  v7 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v27, v33, 16);
  if ( v7 )
  {
    v8 = v7;
    v9 = 0;
    v10 = *(_QWORD *)v28;
    do
    {
      for ( i = 0; i != v8; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v28 != v10 )
          objc_enumerationMutation(v6);
        v12 = *(void **)(*((_QWORD *)&v27 + 1) + 8LL * (_QWORD)i);
        v13 = (unsigned int)objc_msgSend(v12, "command");
        v14 = objc_retain(v12);
        -[DLWMkcpConnection handleOption:](self, "handleOption:", -[DLWMkcpSendingWorker option](v14, "option"));
        if ( v13 )
        {
          if ( v13 == 1 )
          {
            v15 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection receivingWorker](self, "receivingWorker"));
            -[DLWMkcpReceivingWorker processSegment:](v15, "processSegment:", v14);
            objc_release(v15);
            if ( !v9 )
              v9 = +[NSMutableData new](&OBJC_CLASS___NSMutableData, "new");
            v16 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection receivingWorker](self, "receivingWorker"));
            -[DLWMkcpReceivingWorker readToData:](v16, "readToData:", v9);
          }
          else if ( (unsigned int)-[DLWMkcpSendingWorker command](v14, "command") == 2 )
          {
            v31 = NSLocalizedDescriptionKey;
            v32 = CFSTR("mkcp recv terminate command");
            v16 = objc_retainAutoreleasedReturnValue(
                    +[NSDictionary dictionaryWithObjects:forKeys:count:](
                      &OBJC_CLASS___NSDictionary,
                      "dictionaryWithObjects:forKeys:count:",
                      &v32,
                      &v31,
                      1));
            v18 = objc_retainAutoreleasedReturnValue(
                    +[NSError errorWithDomain:code:userInfo:](
                      &OBJC_CLASS___NSError,
                      "errorWithDomain:code:userInfo:",
                      CFSTR("DLWMkcpErrorDomain"),
                      -3,
                      v16));
            -[DLWMkcpConnection closeWithError:](self, "closeWithError:", v18);
            objc_release(v18);
          }
          else
          {
            v19 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection sendingWorker](self, "sendingWorker"));
            -[DLWMkcpSendingWorker processReceivingNext:](
              v19,
              "processReceivingNext:",
              -[DLWMkcpSendingWorker receivingNext](v14, "receivingNext"));
            objc_release(v19);
            v20 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection receivingWorker](self, "receivingWorker"));
            -[DLWMkcpReceivingWorker processSendingNext:](
              v20,
              "processSendingNext:",
              -[DLWMkcpSendingWorker sendingNext](v14, "sendingNext"));
            objc_release(v20);
            v16 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection roundTrip](self, "roundTrip"));
            -[DLWMkcpReceivingWorker updatePeerRTO:current:](
              v16,
              "updatePeerRTO:current:",
              -[DLWMkcpSendingWorker peerRTO](v14, "peerRTO"),
              v5);
          }
        }
        else
        {
          v17 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection sendingWorker](self, "sendingWorker"));
          v16 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection roundTrip](self, "roundTrip"));
          -[DLWMkcpSendingWorker processSegment:segment:rto:](
            v17,
            "processSegment:segment:rto:",
            v5,
            v14,
            -[DLWMkcpReceivingWorker timeout](v16, "timeout"));
          objc_release(v14);
          v14 = v17;
        }
        objc_release(v16);
        objc_release(v14);
      }
      v8 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v27, v33, 16);
    }
    while ( v8 );
  }
  else
  {
    v9 = 0;
  }
  objc_release(v6);
  if ( -[NSMutableData length](v9, "length") && v22 )
  {
    v21 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection queue](self, "queue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_10044E1D4;
    block[3] = &unk_100718890;
    v24 = objc_retain(v22);
    v25 = self;
    v26 = objc_retain(v9);
    dispatch_async((dispatch_queue_t)v21, block);
    objc_release(v21);
    objc_release(v26);
    objc_release(v24);
  }
  objc_release(v9);
  objc_release(v22);
  objc_release(v6);
}
