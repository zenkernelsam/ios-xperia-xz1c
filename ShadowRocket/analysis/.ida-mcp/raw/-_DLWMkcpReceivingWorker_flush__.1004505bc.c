// -[DLWMkcpReceivingWorker flush:] @ 0x1004505bc
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWMkcpReceivingWorker flush:](DLWMkcpReceivingWorker *self, SEL a2, unsigned int a3)
{
  __int64 v3; // x19
  DLWMkcpConnection *v5; // x21
  DLWMkcpRoundTripInfo *v6; // x22
  void *v7; // x23
  DLWMkcpAckList *v8; // x20

  v3 = *(_QWORD *)&a3;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMkcpReceivingWorker conn](self, "conn"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection roundTrip](v5, "roundTrip"));
  v7 = (void *)-[DLWMkcpRoundTripInfo timeout](v6, "timeout");
  objc_release(v6);
  objc_release(v5);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWMkcpReceivingWorker ackList](self, "ackList"));
  -[DLWMkcpAckList flush:rto:](v8, "flush:rto:", v3, v7);
  objc_release(v8);
}
