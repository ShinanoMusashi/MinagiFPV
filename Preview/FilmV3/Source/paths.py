"""Waterline, take III. 60 Hz director's notes in metres/degrees and FULL edit seconds.
Rows contain look and position targets. Only launch and the post-crash restart
set the body transform. UE's pilot, swept collision and rotors run on every flight step. The epilogue uses a separate camera.
"""
import numpy as np
def smooth(t):
    t=np.clip(t,0.,1.);return t*t*(3-2*t)
def curve(keys,tt,flat=(False,False)):
    # Interpolating C2 cubic. Interior keys share velocity AND acceleration.
    a=np.asarray(keys,float);x,y=a[:,0],a[:,1:];d=np.diff(x);assert np.min(d)>0
    slope=np.diff(y,axis=0)/d[:,None];n=len(a)
    M=np.zeros((n,n));R=np.zeros_like(y)
    for i in range(1,n-1):
        h,k=d[i-1],d[i]
        M[i,i-1:i+2]=k,2*(h+k),h
        R[i]=3*(k*slope[i-1]+h*slope[i])
    M[0,0]=M[-1,-1]=1
    if not flat[0]:M[0,1]=.5;R[0]=1.5*slope[0]
    if not flat[1]:M[-1,-2]=.5;R[-1]=1.5*slope[-1]
    V=np.linalg.solve(M,R)
    j=np.clip(np.searchsorted(x,tt,side='right')-1,0,n-2)
    u=np.clip((tt-x[j])/d[j],0.,1.)[:,None];k=smooth(u)
    return (1-k)*y[j]+k*y[j+1]+d[j,None]*u*(1-u)*((1-u)*V[j]-u*V[j+1])
def soften(x,s):
    n=int(s*60*3);k=np.exp(-.5*(np.arange(-n,n+1)/(s*60))**2);k/=sum(k)
    return np.convolve(np.pad(x,(n,n),mode='edge'),k,'valid')
def shaped(keys,t):
    return curve(keys,t,(True,True))[:,0]
def approach(t):
    # The same push-in dips below the crosspiece and arcs onto the launch pad.
    return curve([(0,-15,34.4,9.3,301,-14),(2,-9.35,30.65,7.95,294,-13),
            (4,-3.42,27.33,5.48,285,-9),(5.16,-1.26,24.54,3.63,277,-6),
            (6,-.26,21.49,2.70,267,-1),(7.43,-.87,14.86,1.74,252,4),
            (8.85,-3.53,7.41,1.41,245,7),(9.85,-5.82,1.69,2.28,207,-3),
            (10.56,-6.83,-1.41,2.68,136,-4),(11.42,-7.04,-2.59,2.05,56,-5),
            (12,-7.02,-2.69,1.6605,37,5.5)],t,(False,True))
def first(t):
    # Keep the right edge of the bench as a pivot. Cut obliquely across the
    # sleepers and use the sand bar to read the speed and the lens height.
    a=curve([
      (18.64,-7.02,-2.69,1.6605,37,5.5),(19.48,-6.47,-2.45,2.69,12,-.5),(20.7,-3.28,-2.14,2.88,-17,-4),
      (21.86,-.67,-2.49,2.65,-65,-1),(22.68,-.19,-3.63,2.57,-91,1),(23.69,-.18,-5.54,2.59,-135,-8),
      (24.57,-.69,-6.13,2.46,-207,-9),(25.67,-.85,-5.49,2.52,-254,-4),(26.50,-.21,-4.68,2.71,-269,-4),
      (27.32,-.04,-2.54,2.76,-260,-4),(28.22,-.85,.84,2.32,-217,-13),(29.36,-5.63,1.45,1.95,-182,-14),
      (30.57,-13.56,1.37,1.65,-179,-15),(31.39,-17.97,1.50,1.5,-201,-24),(32.21,-20.06,2.84,1.38,-246,-29),
      (33.12,-19.06,5.51,1.45,-315,-13),(34.37,-13.44,7.28,1.34,-335,-8),(35.70,-6.67,8.85,.97,-333,-14),
      (36.87,-3.05,10.11,.65,-324,-22),(37.85,-1.35,11.75,.56,-303,-16),(38.83,-.78,14.03,.71,-281,-4),
      (40.10,-.43,18.8,1.33,-272,4),(41.11,-.16,24.55,1.97,-266,8),(42.34,-1.17,33.0,3.62,-248,13),
      (43.71,-7.74,41.94,8.58,-212,25),(44.88,-16.67,45.12,14.84,-173,40),(45.98,-25.18,43.20,17.68,-128,4),
      (47.12,-29.87,36.26,15.09,-89,-24),(48.38,-27.49,26.83,10.08,-48,-26),(49.59,-21.48,20.12,6.26,-38,-13),
      # Keep translating through both rolls. Trade height for a clean exit.
      (50.83,-14.79,15.24,4.45,-35,-4),(51.68,-9.77,11.29,5.60,-30,1),(52.58,-3.53,6.97,4.69,-23,-5),
      (53.49,3.37,5.16,3.58,-2,7),(54.11,8.26,5.68,5.94,10,7),(54.64,12.58,6.80,7.86,17,7),
      (55.05,15.54,7.96,7.46,25,7),(55.67,19.39,10.11,5.24,40,7),(56.19,21.85,12.91,5.10,66,3),
      (57.0,23.16,16.94,7.9,138,5),(57.47,22.06,18.12,8.74,146,4),(58.07,19.18,17.71,7.50,153,3),
      (58.84,15.19,13.80,4.37,208,-11),(59.69,10.79,8.04,2.22,225,-7),(60.54,5.51,5.48,1.36,180,0),
      (61.22,1.98,5.97,1.23,119,-3),(61.89,.52,10.42,1.13,94,-10),(62.29,.04,15.77,.99,90,-3),
      (62.65,-.05,21.72,1.38,88,6),
      # Continue travelling over the crest. The utility pole stays in the
      # same take from the reveal to the physical collision at the foot.
      (63.08,1.17,28.63,3.94,66,15),(63.67,6.32,36.32,9.01,15,2),
      (64.50,15.13,40.45,14.67,-57,-13),(65.22,22.38,39.00,16.41,-96,-22),
      (65.97,26.46,33.08,15.27,-113,-25),(66.61,26.32,25.97,12.65,-111,-24),
      (67.45,22.69,16.05,9.37,-112,-18),(68.20,18.69,7.75,6.78,-108,-15),
      (68.91,15.82,-.02,4.73,-101,-13),(69.25,15.19,-3.65,4.04,-98,-10),
      (69.8,14.0,-9.,3.70,-98,-6)],t,(True,False))
    return a
# Time of the first B frame and end of the match. The A/B views use the same
# controls. Only weather and time differ in the pick-up pass.
shifts={
 'run':[(35.50,37.15,10),(44.13,44.96,0),(57.16,57.43,20)],
 'home':[(77.88,79.32,20),(86.43,87.51,21),(93.08,94.18,1),(105.6,107.08,12),(110.5,112.15,2),(121.3,123.1,22)]}
limits={'open':(0,12),'run':(18,71),'home':(71,132)}
OPEN_LEAD=120
def program(name):
    if name.removeprefix('scout') in STUDIES:return study(name)
    alt=name.endswith('alt');k=name.removesuffix('alt')
    st,end=limits[k];t=st+np.arange(-OPEN_LEAD if k=='open' else 0,(end-st)*60)/60
    rows=np.zeros((len(t),20))
    if k=='run':a=first(t)
    elif k=='home':a=second(return_clock(t))
    elif k=='open':
        # Settle the pilot, the lens and the mirror on the tangent extension.
        # Neither picture nor sound from these two seconds enters the cut.
        a=approach(t)
        a[:OPEN_LEAD]=a[OPEN_LEAD]+(a[OPEN_LEAD+1]-a[OPEN_LEAD])*(60*t[:OPEN_LEAD,None])
    else:raise ValueError(k)
    if k=='run':
        # Lead the roll with a few degrees of headroom on the lake side.
        a[:,3]+=14.5*smooth((t-52.10)/2.06)*(1-smooth((t-54.94)/1.73))
    xyz=a[:,:3]
    vel=np.gradient(xyz,axis=0)*60
    acceleration=np.gradient(vel,axis=0)*60
    head=np.deg2rad(a[:,3])
    # Command bank in proportion to transverse specific force. Preload a
    # fraction of the stick before a bend. UE adds its own small weight shift.
    drag=-np.sin(head)*acceleration[:,0]+np.cos(head)*acceleration[:,1]
    roll=soften(np.rad2deg(np.arctan2(drag,9.81)),.26)
    bank=np.clip(np.interp(t+.18,t,roll)*.74,-33.,33.)
    rows[:,5:8]=xyz*100
    rows[:,8:10]=a[:,3:5]
    rows[:,10]=100
    rows[:,12:15]=vel*100;rows[:,15]=bank;rows[:,17]=.43;rows[:,19]=1
    w=np.full(len(t),11 if k=='home' else 0)
    if k=='run':
        rows[t<=18.64,0]=3;rows[t>=30,0]=6
        rows[(t<23.4)|((t>=50.5)&(t<70.82)),3:5]=1
        rows[(t>=56.63)&(t<61.47),3:5]=0
        rows[(t>=64.69)&(t<68.39),3:5]=0
        rows[(t>=61.56)&(t<64.12),3]=2
        rows[:,15]*=1-.20*smooth((t-61.2)/.75)*(1-smooth((t-65)/2))
        rows[:,18]=1.35*smooth((t-28)/1.5)*(1-smooth((t-68.2)/.6))
        rows[(t>=61.86)&(t<62.69),11]=1
        rows[t>=35.45,17]=.58
        for at,action in [(51.45,1),(54.08,2),(55.17,2),(56.94,3)]:
            rows[round((at-st)*60),16]=action
        damp=smooth((t-53.53)/.55)*(1-smooth((t-55.65)/.48))+smooth((t-56.5)/.44)*(1-smooth((t-57.98)/.57))
        rows[:,15]*=1-damp;rows[(t>=54.18)&(t<55.27),15]+=180
    if k=='home':home_controls(t,rows)
    if alt:rows[:,19]=-1
    for u,v,condition in shifts.get(k,[]):
        w[t>=(v+.2 if alt else u)]=condition
        if alt:
            rows[(t>=u-.7)&(t<u),19]=0
            rows[(t>=u)&(t<v),19]=1
    rows[:,1]=w//10;rows[:,2]=w%10
    if alt:rows=rows[:np.flatnonzero(rows[:,19]>0)[-1]+1]
    # Small uncorrelated corrections on the sticks, before the lag and
    # rate limits. A short gust near the tree gives way to a calm landing.
    if k in ('run','home'):
        active=np.isin(rows[:,0],[0,6])
        q=t[:len(rows)];g=active*smooth((q-(19 if k=='run' else 73.65))/.9)*(1-smooth((q-126)/3))
        rows[:,8]+=g*(.22*np.sin(4.75*q)+.14*np.cos(7.32*q))
        rows[:,9]+=g*(.19*np.sin(5.2*q)+.16*np.cos(3.95*q))
        rows[:,15]+=g*(.47*np.cos(4.9*q)+.23*np.sin(6.88*q))
    return rows
def second(t):
    # The first two and a half seconds are flown by the radio physics integrator. Carry
    # its outgoing speed into the gate. Follow the SAME approach up to the
    # temple, loop down the steps and come back out along the camphor roots.
    return curve([
      (74.74,-.59,31.38,3.57,-80,-1),(75,-.562,30.033,3.302,-79.88,8.4),(75.45,-.43,27.76,2.91,-84.5,3.2),
      (76.44,-.03,22.35,2.38,-95,-1),(77.64,-1.64,14.61,2.06,-107,1),(78.71,-4.03,6.88,2.36,-106,3),
      (79.64,-5.89,.71,2.88,-104,6),(80.40,-6.91,-4.45,3.08,-99,11),
      (81.16,-7.51,-9.77,4.28,-96,17),(82.10,-7.95,-16.42,6.48,-88,19),
      (83.04,-7.13,-21.50,7.81,-73,11),(83.66,-6.68,-23.21,8.09,-74,5),
      (84.24,-7.31,-23.67,8.34,-87,5),(84.82,-8.06,-22.24,8.50,-98,4),
      (85.68,-8.38,-18.26,7.36,-102,1),(86.46,-7.66,-14.62,6.03,-57,-6),
      (87.28,-6.86,-10.78,4.84,42,-13),(87.99,-6.37,-7.16,3.62,73,-15),
      (88.95,-5.63,-3.63,2.78,43,-5),(89.92,-2.41,-2.27,2.57,1,-1),
      (91.45,5.08,-2.34,2.54,-26,6),(92.40,9.45,-2.41,2.94,-99,4),
      (93.12,11.71,-1.41,2.82,-174,-1),(93.97,11.53,1.61,2.34,-221,-5),
      # Keep the near pillar as a foreground anchor. Aim before the crossing
      # so yaw shares angular travel between the entry and the orbit.
      (95.77,7.76,7.96,1.48,-233,1),(97.85,1.46,14.62,1.03,-256,8),
      (98.76,.39,18.55,1.59,-266,8),(99.13,.30,20.41,1.90,-287,8),
      (99.83,.04,23.22,2.21,-370,5),(100.53,1.06,25.92,2.59,-435,2),
      (101.65,4.87,27.91,3.30,-474,-5),(102.99,8.25,23.86,4.86,-523,-13),
      (104.29,6.64,17.74,3.99,-574,-8),(105.99,1.27,14.59,2.32,-628,7),
      # Use the second pillar and the moon for the light change, then travel
      # all the way back to the railhead. No cut between water and fireflies.
      (107.49,-3.08,14.17,1.69,-642,11),(109.30,-6.52,16.98,1.87,-659,21),
      (110.88,-7.34,22.11,3.72,-668,34),(112.13,-4.25,26.62,6.69,-717,7),
      (113.47,2.62,26.72,7.71,-775,-18),(114.50,6.20,21.19,6.65,-820,-20),
      (115.83,7.43,10.13,3.50,-811,-12),(116.96,7.27,2.28,2.48,-809,-1),
      (117.95,6.32,-1.78,2.31,-785,1),(118.58,4.79,-2.36,2.47,-829,4),
      (119.64,1.21,-2.14,2.17,-890,1),(120.70,-3.11,-2.26,2.45,-895,5),
      (121.54,-5.25,-3.31,2.81,-856,9),(122.54,-6.04,-6.81,3.88,-827,9),
      (124.0,-7.31,-11.26,4.87,-814,8),(125.65,-7.91,-16.34,6.41,-809,8.6),
      (127.65,-7.82,-20.72,7.38,-805,13),(129.45,-7.10,-23.17,8.14,-801,5),
      (130.85,-6.93,-23.67,8.33,-796,3),(132,-6.87,-23.88,8.40,-794,2.8)],t,(False,True))
def return_clock(t):
    return t+1.5*(1-smooth((t-74.25)/11.70))
def home_controls(t,rows):
    t=return_clock(t)
    rows[:150]=np.array([[2,1,1,1,1,-25,3910,279,-92,0,100,0,1122+j,0,0,0,0,.32,1.6,1] for j in range(150)])
    rows[(t>=75.)&(t<75.5),3:5]=1
    rows[(t>=77.1)&(t<117.9),0]=6
    rows[t>=106,17]=.51
    rows[:,18]=np.maximum(rows[:,18],1.15*smooth((t-75)/1.)*(1-smooth((t-118)/2.)))

# Additional camera for the four registered UE passes. The drawing is extracted
# from geometry/lighting, before any material, fog or lake reflection is present.
SPAN=16
STUDIES={'ink':(1,0,3.25),'clay':(2,1.9,6),'color':(3,4,9),'lit':(4,7,11.75),'finish':(5,9.75,SPAN)}
def study(name):
    style,first,end=STUDIES[name.removeprefix('scout')]
    if name.startswith('scout'):first,end=0,SPAN
    t=np.arange(SPAN*60,dtype='f8')/60
    # A single moving point of view, its own focus marks. Camera retreats on the
    # side of the station, crosses the rail, arcs past the stone bank, slips
    # between the two uprights and finally places the station in their centre.
    v=curve([
        (0,   -4.94, 2.10, 2.57,   -.64,-4.08,3.36, 74),
        (2.4, -3.91, 4.73, 2.97,   -.16,-4.29,3.20, 72),
        (5,    -.78, 7.72, 3.52,    .62,-4.22,3.27, 69),
        (7.5,  1.75,11.88, 3.41,    .75,-3.96,3.38, 65),
        (9.6,   .78,17.00, 2.38,    .27,-3.89,3.32, 63),
        (11,    .04,21.41, 1.79,    .01,-3.80,3.21, 62),
        (12,   -.12,25.19, 1.73,    .00,-2.05,3.15, 62),
        (13.4, -.10,30.26, 1.84,    .01, 3.70,3.18, 61),
        (14.8, -.03,34.30, 2.29,    .02, 7.05,3.21, 60),
        (16.2,    0,36.07, 2.60,     .0, 8.70,3.16, 59.5)
    ],t,(False,True))
    loc=v[:,:3];aim=v[:,3:6]-loc
    r=np.zeros((len(t),20))
    r[:,0]=7;r[:,2]=1 if style==5 else 0
    r[:,5:8]=100*loc
    r[:,8]=np.degrees(np.arctan2(aim[:,1],aim[:,0]))
    r[:,9]=np.degrees(np.arctan2(aim[:,2],np.hypot(aim[:,0],aim[:,1])))
    r[:,10]=v[:,6]
    r[:,12:15]=np.gradient(r[:,5:8],axis=0)*60
    r[:,16]=style
    r[:,19]=np.where(t>=first,1,np.where(t>=first-1,0,-1))
    return r[:round(end*60)]
