// -[DLWServer isEqual:] @ 0x100064f1c
bool __cdecl -[DLWServer isEqual:](DLWServer *self, SEL a2, id a3)
{
  DLWServer *v4; // x0
  DLWServer *v5; // x19
  NSString *v6; // x21
  NSString *v7; // x22
  NSString *v8; // x20
  NSString *v9; // x22

  v4 = (DLWServer *)objc_retain(a3);
  v5 = v4;
  LOBYTE(v6) = 0;
  if ( self && v4 )
  {
    if ( self == v4 )
    {
      LOBYTE(v6) = 1;
      goto LABEL_10;
    }
    if ( !(unsigned int)-[DLWServer isMemberOfClass:](v4, "isMemberOfClass:", objc_opt_class(&OBJC_CLASS___DLWServer)) )
      goto LABEL_8;
    v6 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v5, "uuid"));
    if ( v6 )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](self, "uuid"));
      objc_release(v7);
      objc_release(v6);
      if ( v7 )
      {
        v8 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](self, "uuid"));
        v9 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v5, "uuid"));
        LOBYTE(v6) = -[NSString isEqualToString:](v8, "isEqualToString:", v9);
        objc_release(v9);
        objc_release(v8);
        goto LABEL_10;
      }
LABEL_8:
      LOBYTE(v6) = 0;
    }
  }
LABEL_10:
  objc_release(v5);
  return (char)v6;
}
