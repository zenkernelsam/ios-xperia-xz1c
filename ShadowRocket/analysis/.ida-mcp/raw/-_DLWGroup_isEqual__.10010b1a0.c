// -[DLWGroup isEqual:] @ 0x10010b1a0
bool __cdecl -[DLWGroup isEqual:](DLWGroup *self, SEL a2, id a3)
{
  DLWGroup *v4; // x19
  NSString *v5; // x21
  NSString *v6; // x22
  unsigned __int8 v7; // w20

  v4 = (DLWGroup *)objc_retain(a3);
  if ( self == v4 )
  {
    v7 = 1;
  }
  else if ( (unsigned int)-[DLWGroup isMemberOfClass:](v4, "isMemberOfClass:", objc_opt_class(self)) )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWGroup name](self, "name"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWGroup name](v4, "name"));
    v7 = -[NSString isEqualToString:](v5, "isEqualToString:", v6);
    objc_release(v6);
    objc_release(v5);
  }
  else
  {
    v7 = 0;
  }
  objc_release(v4);
  return v7;
}
