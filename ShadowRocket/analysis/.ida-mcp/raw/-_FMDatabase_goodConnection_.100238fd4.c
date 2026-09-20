// -[FMDatabase goodConnection] @ 0x100238fd4
bool __cdecl -[FMDatabase goodConnection](FMDatabase *self, SEL a2)
{
  id v2; // x0
  void *v3; // x20
  bool v4; // w19

  if ( !self->_isOpen )
    return 0;
  v2 = objc_retainAutoreleasedReturnValue(-[FMDatabase executeQuery:](self, "executeQuery:", CFSTR("select name from sqlite_master where type='table'")));
  v3 = v2;
  v4 = v2 != 0;
  if ( v2 )
    objc_msgSend(v2, "close");
  objc_release(v3);
  return v4;
}
