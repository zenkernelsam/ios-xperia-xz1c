// -[DLWServer isSelected] @ 0x100064dfc
bool __cdecl -[DLWServer isSelected](DLWServer *self, SEL a2)
{
  NSString *v2; // x19
  unsigned __int8 v3; // w20

  if ( !qword_100801478 )
    return 0;
  v2 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](self, "uuid"));
  v3 = -[NSString isEqualToString:](v2, "isEqualToString:", qword_100801478);
  objc_release(v2);
  return v3;
}
