// -[DLWConfigReader mitmTrustedBySystem] @ 0x100169a78
bool __cdecl -[DLWConfigReader mitmTrustedBySystem](DLWConfigReader *self, SEL a2)
{
  id v2; // x0
  void *v3; // x19
  bool v4; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader mitmItem](self, "mitmItem"));
  v3 = v2;
  if ( v2 )
    v4 = (unsigned int)objc_msgSend(v2, "trustEvaluate") == 1;
  else
    v4 = 0;
  objc_release(v3);
  return v4;
}
