// sub_100045FA0 @ 0x100045fa0
void __usercall sub_100045FA0(void *a1@<X0>, __int64 a2@<X8>)
{
  __CFString *v3; // x20
  const __CFString *v4; // x0

  v3 = objc_retain(a1);
  *(_OWORD *)a2 = 0u;
  *(_OWORD *)(a2 + 16) = 0u;
  *(_DWORD *)(a2 + 32) = 0;
  if ( -[__CFString length](v3, "length") )
    v4 = v3;
  else
    v4 = CFSTR("198.18.0.0/15");
  if ( (sub_100045D50(v4, a2) & 1) == 0 )
    sub_100045D50(CFSTR("198.18.0.0/15"), a2);
  objc_release(v3);
}
