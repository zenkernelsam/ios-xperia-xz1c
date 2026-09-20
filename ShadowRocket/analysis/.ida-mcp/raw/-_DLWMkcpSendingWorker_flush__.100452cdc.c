// -[DLWMkcpSendingWorker flush:] @ 0x100452cdc
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWMkcpSendingWorker flush:](DLWMkcpSendingWorker *self, SEL a2, unsigned int a3)
{
  __int64 v3; // x19
  DLWMkcpConnection *v5; // x21
  DLWMkcpConfig *v6; // x22
  unsigned int v7; // w23
  unsigned int v8; // w8
  unsigned int v9; // w21
  DLWMkcpConnection *v10; // x22
  DLWMkcpConfig *v11; // x23
  unsigned int v12; // w24
  DLWMkcpSendingWindow *v13; // x22
  unsigned __int8 v14; // w23
  DLWMkcpSendingWindow *v15; // x22
  DLWMkcpConnection *v16; // x23
  DLWMkcpRoundTripInfo *v17; // x24
  unsigned int v18; // w21
  DLWMkcpConnection *v19; // x20

  v3 = *(_QWORD *)&a3;
  if ( !-[DLWMkcpSendingWorker closed](self, "closed") )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWMkcpSendingWorker conn](self, "conn"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection config](v5, "config"));
    v7 = -[DLWMkcpConfig sendingInFlightSize](v6, "sendingInFlightSize");
    objc_release(v6);
    objc_release(v5);
    LODWORD(v5) = -[DLWMkcpSendingWorker remoteNextNumber](self, "remoteNextNumber");
    v8 = (_DWORD)v5 - -[DLWMkcpSendingWorker firstUnacknowledged](self, "firstUnacknowledged");
    if ( v7 >= v8 )
      v9 = v8;
    else
      v9 = v7;
    v10 = objc_retainAutoreleasedReturnValue(-[DLWMkcpSendingWorker conn](self, "conn"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection config](v10, "config"));
    if ( -[DLWMkcpConfig congestion](v11, "congestion") )
    {
      v12 = -[DLWMkcpSendingWorker controlWindow](self, "controlWindow");
      objc_release(v11);
      objc_release(v10);
      if ( v9 > v12 )
        v9 = -[DLWMkcpSendingWorker controlWindow](self, "controlWindow");
    }
    else
    {
      objc_release(v11);
      objc_release(v10);
    }
    v13 = objc_retainAutoreleasedReturnValue(-[DLWMkcpSendingWorker window](self, "window"));
    v14 = -[DLWMkcpSendingWindow isEmpty](v13, "isEmpty");
    objc_release(v13);
    if ( (v14 & 1) == 0 )
    {
      v15 = objc_retainAutoreleasedReturnValue(-[DLWMkcpSendingWorker window](self, "window"));
      v16 = objc_retainAutoreleasedReturnValue(-[DLWMkcpSendingWorker conn](self, "conn"));
      v17 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection roundTrip](v16, "roundTrip"));
      -[DLWMkcpSendingWindow flush:rto:maxInFlightSize:](
        v15,
        "flush:rto:maxInFlightSize:",
        v3,
        -[DLWMkcpRoundTripInfo timeout](v17, "timeout"),
        20 * v9);
      objc_release(v17);
      objc_release(v16);
      objc_release(v15);
      -[DLWMkcpSendingWorker setFirstUnacknowledgedUpdated:](self, "setFirstUnacknowledgedUpdated:", 0);
    }
    v18 = -[DLWMkcpSendingWorker firstUnacknowledgedUpdated](self, "firstUnacknowledgedUpdated");
    -[DLWMkcpSendingWorker setFirstUnacknowledgedUpdated:](self, "setFirstUnacknowledgedUpdated:", 0);
    if ( v18 )
    {
      v19 = objc_retainAutoreleasedReturnValue(-[DLWMkcpSendingWorker conn](self, "conn"));
      -[DLWMkcpConnection ping:command:](v19, "ping:command:", v3, 3);
      objc_release(v19);
    }
  }
}
