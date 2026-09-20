// -[DLWMkcpReceivingWorker processSendingNext:] @ 0x100450338
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWMkcpReceivingWorker processSendingNext:](DLWMkcpReceivingWorker *self, SEL a2, unsigned int a3)
{
  __int64 v3; // x19
  DLWMkcpAckList *v4; // x20

  v3 = *(_QWORD *)&a3;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWMkcpReceivingWorker ackList](self, "ackList"));
  -[DLWMkcpAckList clear:](v4, "clear:", v3);
  objc_release(v4);
}
