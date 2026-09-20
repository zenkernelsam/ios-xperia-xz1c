// -[DLWMkcpSendingWindow length] @ 0x100451a08
unsigned __int64 __cdecl -[DLWMkcpSendingWindow length](DLWMkcpSendingWindow *self, SEL a2)
{
  NSMutableArray *v2; // x19
  void *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWMkcpSendingWindow cache](self, "cache"));
  v3 = -[NSMutableArray count](v2, "count");
  objc_release(v2);
  return (unsigned __int64)v3;
}
