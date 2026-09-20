// -[DLWServer isFolded] @ 0x100064e50
bool __cdecl -[DLWServer isFolded](DLWServer *self, SEL a2)
{
  id v3; // x19
  unsigned __int8 v4; // w20

  if ( !-[DLWServer isLocalGroup](self, "isLocalGroup") )
    return self->_folded;
  v3 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  v4 = (unsigned __int8)objc_msgSend(v3, "boolForKey:", CFSTR("DLWServerGroupFolded"));
  objc_release(v3);
  return v4;
}
