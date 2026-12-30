const __int64 product = (__int64)factor * value;
return (int)(product >> 16) + ((int)product >> 15 & 1);
