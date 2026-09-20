// -[DLWServer popSubscribeServers] @ 0x100063c44
id __cdecl -[DLWServer popSubscribeServers](DLWServer *self, SEL a2)
{
  id v3; // x20
  void *v4; // x19
  _QWORD v6[5]; // [xsp+8h] [xbp-38h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(+[DLWServerManager sharedManager](&OBJC_CLASS___DLWServerManager, "sharedManager"));
  v6[0] = _NSConcreteStackBlock;
  v6[1] = 3254779904LL;
  v6[2] = sub_100063CD4;
  v6[3] = &unk_100719DA8;
  v6[4] = self;
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "filteredServersWithOption:block:", 1, v6));
  objc_release(v3);
  return objc_autoreleaseReturnValue(v4);
}
