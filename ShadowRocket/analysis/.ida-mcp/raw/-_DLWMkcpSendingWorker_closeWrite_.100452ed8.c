// -[DLWMkcpSendingWorker closeWrite] @ 0x100452ed8
void __cdecl -[DLWMkcpSendingWorker closeWrite](DLWMkcpSendingWorker *self, SEL a2)
{
  DLWMkcpSendingWindow *v2; // x19

  v2 = objc_retainAutoreleasedReturnValue(-[DLWMkcpSendingWorker window](self, "window"));
  -[DLWMkcpSendingWindow clear:](v2, "clear:", 0xFFFFFFFFLL);
  objc_release(v2);
}
