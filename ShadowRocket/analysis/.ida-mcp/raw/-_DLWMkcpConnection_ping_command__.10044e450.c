// -[DLWMkcpConnection ping:command:] @ 0x10044e450
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWMkcpConnection ping:command:](DLWMkcpConnection *self, SEL a2, unsigned int a3, unsigned __int8 a4)
{
  __int64 v4; // x22
  __int64 v5; // x19
  DLWMkcpCmdOnlySegment *v7; // x21
  DLWMkcpReceivingWorker *v8; // x22
  DLWMkcpSendingWorker *v9; // x22
  DLWMkcpRoundTripInfo *v10; // x22

  v4 = a4;
  v5 = *(_QWORD *)&a3;
  v7 = +[DLWMkcpCmdOnlySegment new](&OBJC_CLASS___DLWMkcpCmdOnlySegment, "new");
  -[DLWMkcpSegment setConv:](v7, "setConv:", -[DLWMkcpConnection conversation](self, "conversation"));
  -[DLWMkcpSegment setCommand:](v7, "setCommand:", v4);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection receivingWorker](self, "receivingWorker"));
  -[DLWMkcpCmdOnlySegment setReceivingNext:](
    v7,
    "setReceivingNext:",
    -[DLWMkcpReceivingWorker nextNumber](v8, "nextNumber"));
  objc_release(v8);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection sendingWorker](self, "sendingWorker"));
  -[DLWMkcpCmdOnlySegment setSendingNext:](
    v7,
    "setSendingNext:",
    -[DLWMkcpSendingWorker firstUnacknowledged](v9, "firstUnacknowledged"));
  objc_release(v9);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection roundTrip](self, "roundTrip"));
  -[DLWMkcpCmdOnlySegment setPeerRTO:](v7, "setPeerRTO:", -[DLWMkcpRoundTripInfo timeout](v10, "timeout"));
  objc_release(v10);
  if ( -[DLWMkcpConnection state](self, "state") == 1 )
    -[DLWMkcpSegment setOption:](v7, "setOption:", 1);
  -[DLWMkcpConnection writeSegment:](self, "writeSegment:", v7);
  -[DLWMkcpConnection setLastPingTime:](self, "setLastPingTime:", v5);
  objc_release(v7);
}
