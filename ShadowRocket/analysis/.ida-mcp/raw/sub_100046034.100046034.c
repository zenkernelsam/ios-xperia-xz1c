// sub_100046034 @ 0x100046034
void sub_100046034()
{
  id v0; // x19
  void *v1; // x20
  _OWORD v2[2]; // [xsp+Ch] [xbp-34h] BYREF
  int v3; // [xsp+2Ch] [xbp-14h]

  v0 = objc_retainAutoreleasedReturnValue((id)sub_100046004());
  v1 = objc_retainAutoreleasedReturnValue(objc_msgSend(v0, "stringForKey:", CFSTR("group.com.liguangming.FakeIPRange")));
  sub_100045FA0(v2);
  xmmword_100801428 = v2[0];
  xmmword_100801438 = v2[1];
  dword_100801448 = v3;
  objc_release(v1);
  objc_release(v0);
}
