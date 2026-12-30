# Copyright (c) 2026 Andrew Youll. MIT licence (see LICENSE).
# The functions of CLib's that MWCCLib supplies itself, under their own names
f1='acos asin atan cos sin tan acosh asinh atanh cosh sinh tanh exp exp2 expm1 log log10 log1p log2 logb cbrt fabs sqrt erf erfc lgamma tgamma ceil floor nearbyint rint round trunc'.split()
fi='ilogb lrint llrint lround llround'.split()
f2='atan2 hypot pow fmod remainder copysign nextafter fdim fmax fmin'.split()
oth='frexp ldexp modf scalbn scalbln remquo nan fma nexttoward'.split()
MATH=[n+s for n in f1+fi+f2+oth for s in('','f')]
CLASS='__fpclassifyd __fpclassifyf __signbitd __signbitf __copysignd __copysignf'.split()
PRINT='printf fprintf sprintf snprintf vprintf vfprintf vsprintf vsnprintf _printf _fprintf _sprintf _snprintf _vfprintf'.split()
SCAN='scanf fscanf sscanf vscanf vfscanf vsscanf'.split()
LIB='strtod strtof atof atexit abort _Exit quick_exit at_quick_exit difftime'.split()	# (strtold is only a macro in CLib)
FENV='feclearexcept fegetexceptflag feraiseexcept fesetexceptflag fetestexcept fegetround fesetround fegetenv feholdexcept fesetenv feupdateenv'.split()
CPLX=[n+x for n in 'cacos casin catan ccos csin ctan cacosh casinh catanh ccosh csinh ctanh cexp clog cabs cpow csqrt carg cimag conj cproj creal'.split() for x in('','f')]+[f'_cx{t}_{o}' for t in 'df' for o in 'mul div rdv'.split()]
FP=set(CPLX+MATH+CLASS+PRINT+SCAN+LIB+FENV)
# C90's are beside MWCCLib's own names for them; the rest are in files of their own (build.py)
C90=set('acos asin atan atan2 cos sin tan cosh sinh tanh exp frexp ldexp log log10 modf pow sqrt ceil fabs floor fmod __fpclassifyd __signbitd __copysignd'.split())
