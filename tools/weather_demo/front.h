/** Response curves for the accelerated weather demonstration. */
double timeNow,wet,ice,snow,storm,rain,flakes,cam,avatarZ,walkCycle,gust;
double stepAt(double t,double a,double b){return ease((t-a)/(b-a));}
/** Integrate walking and running distance continuously at the two transitions. */
double distanceAt(double t){return .76*t+.54*clamp(t-5.,0.,4.8);}
/** Set a continuous sequence of rain, freezing, drifting snow and thaw. */
void climate(double t){
 timeNow=t;wet=stepAt(t,0,4);ice=stepAt(t,5.5,8.4)*(1-stepAt(t,19,22));
 snow=stepAt(t,9.3,17)*(1-.96*stepAt(t,18.3,23.9));
 storm=stepAt(t,11,14)*(1-stepAt(t,16.3,19.5));
 rain=(.23+.77*stepAt(t,1,3.8))*(1-stepAt(t,4.7,6.6))+.20*stepAt(t,21,23);
 flakes=stepAt(t,8,11)*(1-stepAt(t,16.6,19.2));
 avatarZ=-14-distanceAt(t);
 cam=avatarZ-3.68;
 walkCycle=t<5?t:t<9.8?5+(t-5)/.8:11+(t-9.8);
}
/** One signed wind for the forest, particles, scarf and coat. */
double field(double x,double z,double t){
 double u=t-.054*x-.018*z;
 double s=stepAt(t,11,14)*(1-stepAt(t,16.3,19.5));
 return (.67+.25*sin(2.62*u)+.18*sin(5.4*u+.17*z)+.10*cos(u*1.35))*(.5+.46*stepAt(t,1,4)-.51*stepAt(t,5.8,8.5)+.87*s-.24*stepAt(t,20,23));
}

