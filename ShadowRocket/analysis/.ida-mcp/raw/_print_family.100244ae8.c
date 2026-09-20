// _print_family @ 0x100244ae8
void __fastcall print_family(void *a1, __int64 a2)
{
  id v3; // x0
  void *v4; // x19
  const char *v5; // x8

  v3 = objc_retain(a1);
  v4 = v3;
  switch ( (_DWORD)a2 )
  {
    case 2:
      v5 = "Internet";
      break;
    case 0x17:
      v5 = "IPX";
      break;
    case 0x1E:
      v5 = "Internet6";
      break;
    default:
      objc_msgSend(v3, "appendFormat:", CFSTR("\nProtocol Family %d:\n"), a2);
      goto LABEL_9;
  }
  objc_msgSend(v3, "appendFormat:", CFSTR("\n%s:\n"), v5);
LABEL_9:
  objc_release(v4);
}
