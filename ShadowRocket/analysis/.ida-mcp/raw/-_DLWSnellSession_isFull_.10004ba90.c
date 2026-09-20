// -[DLWSnellSession isFull] @ 0x10004ba90 size=0x40
bool __cdecl -[DLWSnellSession isFull](DLWSnellSession *self, SEL a2)
{
  NSMutableIndexSet *v2; // x19
  bool v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession streamIds](self, "streamIds"));
  v3 = -[NSMutableIndexSet count](v2, "count") != 0;
  objc_release(v2);
  return v3;
}