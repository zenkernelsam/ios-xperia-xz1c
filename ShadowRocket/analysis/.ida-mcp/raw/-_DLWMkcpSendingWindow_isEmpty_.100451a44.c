// -[DLWMkcpSendingWindow isEmpty] @ 0x100451a44
bool __cdecl -[DLWMkcpSendingWindow isEmpty](DLWMkcpSendingWindow *self, SEL a2)
{
  NSMutableArray *v2; // x19
  bool v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWMkcpSendingWindow cache](self, "cache"));
  v3 = -[NSMutableArray count](v2, "count") == 0;
  objc_release(v2);
  return v3;
}
