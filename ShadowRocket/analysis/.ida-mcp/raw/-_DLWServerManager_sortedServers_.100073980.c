// -[DLWServerManager sortedServers] @ 0x100073980
id __cdecl -[DLWServerManager sortedServers](DLWServerManager *self, SEL a2)
{
  id v2; // x19
  NSPredicate *v3; // x20
  void *v4; // x21

  v2 = objc_retainAutoreleasedReturnValue(-[DLWServerManager all](self, "all"));
  v3 = objc_retainAutoreleasedReturnValue(
         +[NSPredicate predicateWithFormat:](
           &OBJC_CLASS___NSPredicate,
           "predicateWithFormat:",
           CFSTR("type != %@"),
           CFSTR("Subscribe")));
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v2, "filteredArrayUsingPredicate:", v3));
  objc_release(v3);
  objc_release(v2);
  return objc_autoreleaseReturnValue(v4);
}
