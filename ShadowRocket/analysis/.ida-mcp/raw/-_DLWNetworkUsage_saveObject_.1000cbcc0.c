// -[DLWNetworkUsage saveObject] @ 0x1000cbcc0
void __cdecl -[DLWNetworkUsage saveObject](DLWNetworkUsage *self, SEL a2)
{
  id v2; // x19
  __int64 v3; // x1
  id v4; // x20
  void *v5; // x21
  void *v6; // x22

  v2 = objc_retainAutoreleasedReturnValue(-[DLWNetworkStats dictionary:](self->stats, "dictionary:", 1));
  v4 = objc_retainAutoreleasedReturnValue((id)sub_100161974(v2, v3));
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "path"));
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "stringByAppendingPathComponent:", CFSTR("NetworkUsage")));
  objc_release(v5);
  +[NSKeyedArchiver safe_archiveRootObject:toFile:](
    &OBJC_CLASS___NSKeyedArchiver,
    "safe_archiveRootObject:toFile:",
    v2,
    v6);
  objc_release(v6);
  objc_release(v4);
  objc_release(v2);
}
