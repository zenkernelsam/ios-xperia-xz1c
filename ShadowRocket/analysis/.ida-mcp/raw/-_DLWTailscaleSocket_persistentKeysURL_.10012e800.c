// -[DLWTailscaleSocket persistentKeysURL] @ 0x10012e800
id __cdecl -[DLWTailscaleSocket persistentKeysURL](DLWTailscaleSocket *self, SEL a2)
{
  id v2; // x19
  void *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue((id)sub_100161974(self, a2));
  v3 = objc_retainAutoreleasedReturnValue(objc_msgSend(v2, "URLByAppendingPathComponent:", CFSTR("tailscale_keys.bin")));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}
