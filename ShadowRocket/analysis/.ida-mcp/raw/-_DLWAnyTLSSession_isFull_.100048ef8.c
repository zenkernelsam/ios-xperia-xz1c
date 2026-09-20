// -[DLWAnyTLSSession isFull] @ 0x100048ef8 size=0x40
bool __cdecl -[DLWAnyTLSSession isFull](DLWAnyTLSSession *self, SEL a2)
{
  NSMutableIndexSet *v2; // x19
  bool v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession streamIds](self, "streamIds"));
  v3 = -[NSMutableIndexSet count](v2, "count") != 0;
  objc_release(v2);
  return v3;
}