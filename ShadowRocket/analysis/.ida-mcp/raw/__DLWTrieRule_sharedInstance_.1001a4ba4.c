// +[DLWTrieRule sharedInstance] @ 0x1001a4ba4
DLWTrieRule *__cdecl +[DLWTrieRule sharedInstance](id a1, SEL a2)
{
  _QWORD block[5]; // [xsp+8h] [xbp-28h] BYREF

  block[0] = _NSConcreteStackBlock;
  block[1] = 3221225472LL;
  block[2] = sub_1001A4C18;
  block[3] = &unk_100718780;
  block[4] = a1;
  if ( qword_1008017E8 != -1 )
    dispatch_once(&qword_1008017E8, block);
  return (DLWTrieRule *)objc_retainAutoreleaseReturnValue((id)qword_1008017F0);
}
