// -[DLWMkcpAckList hasNumbers] @ 0x10044b5c8
bool __cdecl -[DLWMkcpAckList hasNumbers](DLWMkcpAckList *self, SEL a2)
{
  NSMutableArray *v2; // x19
  bool v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWMkcpAckList numbers](self, "numbers"));
  v3 = -[NSMutableArray count](v2, "count") != 0;
  objc_release(v2);
  return v3;
}
