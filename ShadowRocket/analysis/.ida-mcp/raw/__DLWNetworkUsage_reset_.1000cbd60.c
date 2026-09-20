// +[DLWNetworkUsage reset] @ 0x1000cbd60
void __cdecl +[DLWNetworkUsage reset](id a1, SEL a2)
{
  void *v2; // x19
  void *v3; // x20
  __int64 v4; // x1
  id v5; // x21
  void *v6; // x22
  void *v7; // x23

  v2 = (void *)objc_opt_new(&OBJC_CLASS___DLWNetworkStats, a2);
  v3 = objc_retainAutoreleasedReturnValue(objc_msgSend(v2, "dictionary:", 1));
  v5 = objc_retainAutoreleasedReturnValue((id)sub_100161974(v3, v4));
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "path"));
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "stringByAppendingPathComponent:", CFSTR("NetworkUsage")));
  objc_release(v6);
  +[NSKeyedArchiver safe_archiveRootObject:toFile:](
    &OBJC_CLASS___NSKeyedArchiver,
    "safe_archiveRootObject:toFile:",
    v3,
    v7);
  objc_release(v7);
  objc_release(v5);
  objc_release(v3);
  objc_release(v2);
}
