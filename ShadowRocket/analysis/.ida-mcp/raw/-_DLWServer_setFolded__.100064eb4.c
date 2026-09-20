// -[DLWServer setFolded:] @ 0x100064eb4
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWServer setFolded:](DLWServer *self, SEL a2, bool a3)
{
  _BOOL8 v3; // x19
  id v5; // x20

  v3 = a3;
  if ( -[DLWServer isLocalGroup](self, "isLocalGroup") )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
    objc_msgSend(v5, "setBool:forKey:", v3, CFSTR("DLWServerGroupFolded"));
    objc_release(v5);
  }
  else
  {
    self->_folded = v3;
  }
}
