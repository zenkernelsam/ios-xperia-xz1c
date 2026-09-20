// -[DLWConfigReader isEqualFile:] @ 0x100107b24
bool __cdecl -[DLWConfigReader isEqualFile:](DLWConfigReader *self, SEL a2, id a3)
{
  id v4; // x20
  id v5; // x19
  unsigned __int8 v6; // w21

  if ( !a3 )
    return 0;
  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader name](self, "name"));
  v6 = (unsigned __int8)objc_msgSend(v5, "isEqualToString:", v4);
  objc_release(v4);
  objc_release(v5);
  return v6;
}
