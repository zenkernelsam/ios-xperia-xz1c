// -[DLWMkcpSendingWorker processReceivingNextWithoutLock:] @ 0x100452744
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWMkcpSendingWorker processReceivingNextWithoutLock:](
        DLWMkcpSendingWorker *self,
        SEL a2,
        unsigned int a3)
{
  __int64 v3; // x19
  DLWMkcpSendingWindow *v5; // x21

  v3 = *(_QWORD *)&a3;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMkcpSendingWorker window](self, "window"));
  -[DLWMkcpSendingWindow clear:](v5, "clear:", v3);
  objc_release(v5);
  -[DLWMkcpSendingWorker findFirstUnacknowledged](self, "findFirstUnacknowledged");
}
