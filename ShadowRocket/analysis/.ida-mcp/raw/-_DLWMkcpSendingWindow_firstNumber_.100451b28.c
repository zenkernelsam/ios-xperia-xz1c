// -[DLWMkcpSendingWindow firstNumber] @ 0x100451b28
unsigned int __cdecl -[DLWMkcpSendingWindow firstNumber](DLWMkcpSendingWindow *self, SEL a2)
{
  NSMutableArray *v2; // x19
  void *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWMkcpSendingWindow cache](self, "cache"));
  v3 = objc_retainAutoreleasedReturnValue(-[NSMutableArray firstObject](v2, "firstObject"));
  objc_release(v2);
  LODWORD(v2) = (unsigned int)objc_msgSend(v3, "number");
  objc_release(v3);
  return (unsigned int)v2;
}
