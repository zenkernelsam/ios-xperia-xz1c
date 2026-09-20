// -[DLWMkcpSendingWorker isEmpty] @ 0x100452f0c
bool __cdecl -[DLWMkcpSendingWorker isEmpty](DLWMkcpSendingWorker *self, SEL a2)
{
  DLWMkcpSendingWindow *v2; // x19
  unsigned __int8 v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWMkcpSendingWorker window](self, "window"));
  v3 = -[DLWMkcpSendingWindow isEmpty](v2, "isEmpty");
  objc_release(v2);
  return v3;
}
