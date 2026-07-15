class CameraTool extends Module
{
	protected Camera m_oCamera;
	
	protected ref array<vector> m_poss = new array<vector>;
	protected ref array<vector> m_dirs = new array<vector>;
	protected ref array<float> m_fovs = new array<float>;
	protected ref array<float> m_times = new array<float>;
	protected ref array<float> m_roll = new array<float>;

	protected vector velocity;

	protected float yawVelocity;
	protected float pitchVelocity;

	protected float m_CamFOV = 1.0;
	protected float m_TargetFOV = 1.0;
	protected float m_TargetRoll;
	protected float m_DistanceToObject;
	protected bool m_FollowTarget = false;
	protected bool m_FreezePlayer = false;
	protected bool m_OrbitalCam = false;
	protected bool m_FreezeCam = false;

	protected bool m_FreezeMouse = false;
	
	protected float m_time = 0.0;
	protected int m_node = 0;
	protected float m_speedMultiplier = 4.0;
	protected bool m_SplineEnable = false;
	
	static float CAMERA_FOV = 1.0;
	static float CAMERA_TARGETFOV = 1.0;
	static float CAMERA_FOV_SPEED_MODIFIER = 5.0;
	static float CAMERA_SPEED = 5.0;
	static float CAMERA_VELDRAG = 0.9;
	static float CAMERA_MSENS = 0.65;
	static float CAMERA_SMOOTH = 0.80;

	static bool  CAMERA_DOF = false;
	static bool  CAMERA_AFOCUS = true;
	static float CAMERA_BLUR = 0.0;
	static float CAMERA_FLENGTH = 50.0;
	static float CAMERA_FNEAR = 50.0;
	static float CAMERA_FDIST = 0.0;
	static float CAMERA_DOFFSET = 0.0;

	static float CAMERA_SMOOTH_BLUR = 0.0;

	static float EXPOSURE = 0.0;
	static float CHROMABERX = 0.0;
	static float CHROMABERY = 0.0;
	static float HUESHIFT = 0.0;

	static float ROTBLUR = 0.0;
	static float MINDEPTH = 2.5;
	static float MAXDEPTH = 4.5;

	static float RADBLURX = 0.0;
	static float RADBLURY = 0.0;
	static float RADBLUROFFX = 0.0;
	static float RADBLUROFFY = 0.0;

	static float VIGNETTE = 0.0;
	static float VARGB[4] = { 0, 0, 0, 0 };

	static float CARGB[4] = { 0, 0, 0, 1 };

	static int VIEWDISTANCE = 1600;

	protected vector m_CamOffset;
	protected float m_TargetHeightOffset = 1.5;
	
	protected Object m_Target;
	protected vector m_TargetPos;
	
	protected float m_CurrentSmoothBlur;

	void CameraTool()
	{
	}

	void ~CameraTool()
	{
	}
	
	override void onUpdate(float timeslice)
	{
		float speed = 0.2;
		m_CurrentSmoothBlur = Math.Lerp(m_CurrentSmoothBlur, CAMERA_SMOOTH_BLUR, speed);
		PPEffects.SetBlur(m_CurrentSmoothBlur);

		UpdateCamera(timeslice);

		if (KeyState(KeyCode.KC_RBRACKET))
		{
			HoldIncreaseSplineSpeed(timeslice);
		}

		if (KeyState(KeyCode.KC_LBRACKET))
		{
			HoldDecreaseSplineSpeed(timeslice);
		}
	}

	override void RegisterKeyMouseBindings() 
	{
		KeyMouseBinding addPoint  = new KeyMouseBinding(GetModuleType(), "AddPoint", "Add point.");
		KeyMouseBinding startSpline  = new KeyMouseBinding(GetModuleType(), "StartSpline", "Start spline.");
		KeyMouseBinding deletelastPoint  = new KeyMouseBinding(GetModuleType(), "deleteLastPoint", "Delete last point.");
		KeyMouseBinding toggleCamera  = new KeyMouseBinding(GetModuleType(), "ToggleCamera", "Toggle camera.");
		KeyMouseBinding freezeCamera  = new KeyMouseBinding(GetModuleType(), "FreezeCamera", "Freezes camera.");
		KeyMouseBinding freezePlayer  = new KeyMouseBinding(GetModuleType(), "FreezePlayer", "Freezes player.", true);
		KeyMouseBinding followTarget  = new KeyMouseBinding(GetModuleType(), "FollowTarget", "Follows target.", true);
		KeyMouseBinding toggleOrbit   = new KeyMouseBinding(GetModuleType(), "ToggleOrbital", "Toggle orbital mode", true);
		KeyMouseBinding targetCamera  = new KeyMouseBinding(GetModuleType(), "TargetCamera", "Targets objects or positions", true);
		KeyMouseBinding zoomCamera    = new KeyMouseBinding(GetModuleType(), "ZoomCamera", "Zooms camera");
		KeyMouseBinding incCamSpeed   = new KeyMouseBinding(GetModuleType(), "IncCamSpeed", "Increase camera speed");
		KeyMouseBinding decCamSpeed   = new KeyMouseBinding(GetModuleType(), "DecCamSpeed", "Decrease camera speed");
		KeyMouseBinding release       = new KeyMouseBinding(GetModuleType(), "Release", "Release mouse", true);

		KeyMouseBinding incSplineSpeed = new KeyMouseBinding(GetModuleType(), "HoldIncreaseSplineSpeed", "Hold to increase spline speed");
		KeyMouseBinding decSplineSpeed = new KeyMouseBinding(GetModuleType(), "HoldDecreaseSplineSpeed", "Hold to decrease spline speed");

		addPoint.AddBinding("kF");
		startSpline.AddBinding("kP");
		deletelastPoint.AddBinding("kG");
		toggleCamera.AddBinding("kInsert");
		freezeCamera.AddBinding("kBackslash");
		freezePlayer.AddBinding("kCapital");
		followTarget.AddBinding("kH");
		toggleOrbit.AddBinding("kJ");
		targetCamera.AddBinding("mBMiddle");
		zoomCamera.AddBinding("mBRight", KeyMouseActionType.HOLD);
		zoomCamera.AddBinding("kLControl", KeyMouseActionType.HOLD);
		incCamSpeed.AddBinding("mWheelUp");
		decCamSpeed.AddBinding("mWheelDown");
		release.AddBinding("mBRight", KeyMouseActionType.RELEASE);
		incSplineSpeed.AddBinding("kRBracket", KeyMouseActionType.HOLD);
		decSplineSpeed.AddBinding("kLBracket", KeyMouseActionType.HOLD);

		RegisterKeyMouseBinding(addPoint);
		RegisterKeyMouseBinding(startSpline);
		RegisterKeyMouseBinding(deletelastPoint);
		RegisterKeyMouseBinding(toggleCamera);
		RegisterKeyMouseBinding(freezeCamera);
		RegisterKeyMouseBinding(freezePlayer);
		RegisterKeyMouseBinding(followTarget);
		RegisterKeyMouseBinding(toggleOrbit);
		RegisterKeyMouseBinding(targetCamera);
		RegisterKeyMouseBinding(zoomCamera);
		RegisterKeyMouseBinding(incCamSpeed);
		RegisterKeyMouseBinding(decCamSpeed);
		RegisterKeyMouseBinding(release);

		RegisterKeyMouseBinding(incSplineSpeed);
		RegisterKeyMouseBinding(decSplineSpeed);
	}

	Camera GetCamera()
	{
		return m_oCamera;
	}

	void EnableCamera( bool staticCam = false )
	{
		if ( m_oCamera )
		{
			return;
		}

		vector position = "0 0 0";

		if ( COM_GetPB() )
		{
			position = COM_GetPB().GetPosition();
			position[ 1 ] = position[ 1 ] + 2;
		}

		m_oCamera = Camera.Cast(g_Game.CreateObject( "staticcamera", position, false ));
		m_oCamera.SetActive( true );

		if ( !staticCam ) 
		{
			SetFreezePlayer( true );
		}
		
		m_DistanceToObject = 0.0;
	}

	void DisableCamera()
	{
		if ( m_oCamera )
		{
            if( GetGame().GetUIManager().GetMenu() && ( GetGame().GetUIManager().GetMenu().GetID() == 133742 ) )
            {
                GetGame().GetUIManager().Back();
            }

			SetFreezePlayer( false );
			SetFreezeMouse( false );

			vector position;

			if( COM_CTRL() || COM_SHIFT() )
			{
				position = m_oCamera.GetPosition();
				position[ 1 ] = GetGame().SurfaceY( position[ 0 ], position[ 2 ] );
			}
			else
			{
				position = COM_GetCursorPos();
			}

			if ( COM_GetPB() )
			{
				COM_GetPB().SetPosition( position );
			}


			m_oCamera.SetActive( false );

			GetGame().SelectPlayer( NULL, COM_GetPB() );

			GetGame().ObjectDelete( m_oCamera );

			m_oCamera = NULL;

			m_CamFOV = 1.0;
			m_TargetFOV = 1.0;
			m_TargetRoll = 0;

			m_FollowTarget = false;
			m_OrbitalCam = false;

			m_Target = NULL;
			m_TargetPos = vector.Zero;

			PPEffects.ResetDOFOverride();
		}
	}
	
	void ToggleCamera() 
	{
		if ( m_oCamera )
		{
			DisableCamera();
		}
		else
		{
			EnableCamera();
		}
	}
	
	void AddPoint() 
	{
		if ( !m_oCamera || m_SplineEnable) return;

		int count = m_poss.Count();
		int index = count - 1;
		vector pos = m_oCamera.GetPosition();
		m_poss.Insert(pos);
		vector dir = m_oCamera.GetDirection();
		m_dirs.Insert(dir);
		float fov = m_CamFOV;
		m_fovs.Insert(fov);
		vector ori = m_oCamera.GetOrientation();
		float roll = ori[2];
		m_roll.Insert(roll);
		float time = 0;
		if (count > 0) 
			time = m_times[index] + 1.0;
		m_times.Insert(time);

		COM_Message( "Points " + m_poss.Count());
		COM_Message( "Pos " + pos.ToString());
		COM_Message( "Dir " + dir.ToString());
		COM_Message( "fov " + fov);
		COM_Message( "Roll " + roll);
		COM_Message( "Time " + time);
	}
	
	void StartSpline() 
	{
		if ( !m_oCamera && m_fovs.Count() < 2) return;
		m_SplineEnable = !m_SplineEnable;
		m_time = 0.0;
		m_node = 0;
		COM_Message( "Spline " + m_SplineEnable);
	}
	
	float CatmullRom(float y0, float y1, float y2, float y3, float mu)
	{
		float a0 = y0 * (-0.5) + y1 * 1.5 - y2 * 1.5 + y3 * 0.5;
		float a1 = y0 - y1 * (2.5) + y2 * 2 - y3 * 0.5;
		float a2 = y0 * (-0.5) + y2 * 0.5;
		float a3 = y1;

		return a0 * mu * mu * mu + a1 * mu * mu + a2 * mu + a3;
	}
	
	vector CatmullRomVector(vector y0, vector y1, vector y2, vector y3, float mu)
	{
		vector a0 = y0 * (-0.5) + y1 * 1.5 - y2 * 1.5 + y3 * 0.5;
		vector a1 = y0 - y1 * (2.5) + y2 * 2 - y3 * 0.5;
		vector a2 = y0 * (-0.5) + y2 * 0.5;
		vector a3 = y1;

		return a0 * mu * mu * mu + a1 * mu * mu + a2 * mu + a3;
	}

	void PlayForward( float timeslice) { 
		float timeMultiplier = 1.0 / m_speedMultiplier; 
		m_time += timeslice * timeMultiplier; 
		bool goForward = false; 
		bool goBackward = false; 
		int forwardNode = m_node + 1; 
		int BackwardNode = m_node - 1; 
		goForward = m_time >= m_times[forwardNode]; 
		goBackward = m_time < m_times[m_node]; 
		vector ori = m_oCamera.GetOrientation(); 
		
		if (goForward) { 
			int countTimes = m_times.Count(); 
			int nodessize = countTimes - 1; 
			if (forwardNode < nodessize) m_node = m_node + 1; 
			else { 
				m_oCamera.SetPosition(m_poss[forwardNode]); 
				m_oCamera.SetFOV(m_fovs[forwardNode]); 
				if (m_Target) { 
					m_oCamera.LookAt(GetTargetCenter()); 
				} else if (m_TargetPos != vector.Zero) { 
					vector lookDir = m_TargetPos - m_oCamera.GetPosition(); 
					float roll = m_oCamera.GetOrientation()[2]; 
					m_oCamera.SetDirection(lookDir); 
					vector newRoll = m_oCamera.GetOrientation(); 
					newRoll[2] = roll; 
					m_oCamera.SetOrientation(newRoll); 
				} else { 
					m_oCamera.SetDirection(m_dirs[forwardNode]); 
					ori[2] = m_roll[forwardNode]; 
					m_oCamera.SetOrientation(ori); 
				} 
				return; 
			} 
		} 
		
		int countTimes2 = m_times.Count(); 
		int nodessize2 = countTimes2 - 1; 
		int n0, n1, n2, n3; 
		n1 = m_node; 
		n2 = n1 + 1; 
		if (m_node > 0 ) { 
			n0 = n1 - 1; 
		} else { 
			n0 = n1; 
		} 
		int nextnode = m_node + 1; 
		if (nextnode < nodessize2) { 
			n3 = n2 + 1; 
		} else { 
			n3 = n2; 
		} 
		float mu = (m_time - m_times[n1]) / (m_times[n2] - m_times[n1]); 
		m_oCamera.SetFOV(CatmullRom(m_fovs[n0], m_fovs[n1], m_fovs[n2], m_fovs[n3], mu)); 
		m_oCamera.SetPosition(CatmullRomVector(m_poss[n0], m_poss[n1], m_poss[n2], m_poss[n3], mu)); 
		
		if (m_Target) { 
			m_oCamera.LookAt(GetTargetCenter()); 
		} else if (m_TargetPos != vector.Zero) { 
			vector lookDir2 = m_TargetPos - m_oCamera.GetPosition(); 
			float roll2 = CatmullRom(m_roll[n0], m_roll[n1], m_roll[n2], m_roll[n3], mu); 
			m_oCamera.SetDirection(lookDir2); 
			vector newRoll2 = m_oCamera.GetOrientation(); 
			newRoll2[2] = roll2; 
			m_oCamera.SetOrientation(newRoll2); 
		} else { 
			m_oCamera.SetDirection(CatmullRomVector(m_dirs[n0], m_dirs[n1], m_dirs[n2], m_dirs[n3], mu)); 
			float roll_end = CatmullRom(m_roll[n0], m_roll[n1], m_roll[n2], m_roll[n3], mu); 
			ori = m_oCamera.GetOrientation(); 
			ori[2] = roll_end; 
			m_oCamera.SetOrientation(ori); 
		} 
	}

	void deleteLastPoint() 
	{
		if ( !m_oCamera || m_SplineEnable ) return;
		if (m_fovs.Count() < 1) return;
		int count = m_fovs.Count();
		int index = count - 1;
		m_fovs.Remove(index);
		m_poss.Remove(index);
		m_dirs.Remove(index);
		m_times.Remove(index);
		m_roll.Remove(index);
		COM_Message( "Nodes: " + m_fovs.Count());
	}
	
	void TargetCamera() 
	{
		if ( m_oCamera ) 
		{
			if ( GetGame().GetUIManager().IsCursorVisible() ) 
			{
				return;
			}

			if ( m_Target || m_TargetPos != vector.Zero ) 
			{
				m_Target = NULL;
				m_TargetPos = vector.Zero;
			
				SetFreezeMouse(false);

				return;
			}
			
			vector dir = GetGame().GetPointerDirection();
			vector from = GetGame().GetCurrentCameraPosition();
			vector to = from + ( dir * 1000 );
			
			set< Object > objects = COM_GetObjectsAt(from, to);
			
			if ( objects ) 
			{
				if ( objects.Count() > 0) 
				{
					if ( object.IsInherited( EntityAI ) && !object.IsBuilding() )
					{
						vector hitPos = COM_GetCursorPos();

						COM_Message("World hit: " + hitPos.ToString());

						vector localPos = object.WorldToModel(hitPos);

						COM_Message("Local: " + localPos.ToString());

						vector worldAgain = object.ModelToWorld(localPos);

						COM_Message("World again: " + worldAgain.ToString());

						m_Target = object;
						return;
					}
				}
			}
			m_TargetPos = COM_GetCursorPos();
		}
	}

	void SetTarget(Object oObject)
	{
		if (oObject)
		{
			m_Target = oObject;
			m_TargetPos = oObject.GetPosition();
		} else
		{
			m_Target = NULL;
		}
	}
	
	void UpdateCamera( float timeslice) 
	{
		if ( m_oCamera ) 
		{

			if (m_SplineEnable)
			{
				PlayForward(timeslice);
				return;
			}
			if ( m_CamFOV != m_TargetFOV ) 
			{
				m_CamFOV = m_TargetFOV;
				m_oCamera.SetFOV(m_CamFOV);
			}

			vector oldOrient = m_oCamera.GetOrientation();
			if ( oldOrient[2] != m_TargetRoll ) 
			{
			}

			float step = 0.005;

			if (KeyState(KeyCode.KC_LSHIFT))
				step = 0.05;

			if (KeyState(KeyCode.KC_RCONTROL))
			{
				if (KeyState(KeyCode.KC_PRIOR))
					m_TargetHeightOffset += step;

				if (KeyState(KeyCode.KC_NEXT))
					m_TargetHeightOffset -= step;
			}

			Input input = GetGame().GetInput();

			if ( !m_FreezeCam ) 
			{

				float forward = KeyState(KeyCode.KC_W) - KeyState(KeyCode.KC_S);
				float strafe = KeyState(KeyCode.KC_D) - KeyState(KeyCode.KC_A);
				float altitude = KeyState(KeyCode.KC_Q) - KeyState(KeyCode.KC_Z);

				if( KeyState(KeyCode.KC_LSHIFT) ) 
				{
					forward *= 10.0;
					strafe *= 10.0;
					altitude *= 10.0;
				}
				float cam_speed = CAMERA_SPEED;
				float drag = CAMERA_VELDRAG;

				if ( CAMERA_VELDRAG == 0.9 ) 
				{
					cam_speed *= 15.0;
					drag = 0;
				}

				vector up = vector.Up;
				vector direction = m_oCamera.GetDirection();
				vector directionAside = vector.Up * direction;

				up = up * altitude * cam_speed * timeslice;
				direction = direction * forward * cam_speed * timeslice;
				directionAside = directionAside * strafe * cam_speed * timeslice;

				velocity = velocity * drag;
				velocity = ( velocity + direction + directionAside + up );

				vector oldPos = m_oCamera.GetPosition();
				vector newPos = oldPos + velocity;

				float surfaceY = GetGame().SurfaceY( newPos[0], newPos[2] ) + 0.25;
				if ( newPos[1] < surfaceY ) 
				{
					newPos[1] = surfaceY;
				}

				m_oCamera.SetPosition(newPos);
			}

			if ( !m_FreezeMouse ) 
			{
				float yawDiff = input.LocalValue("UAAimLeft") - input.LocalValue("UAAimRight");
				float pitchDiff = input.LocalValue("UAAimDown") - input.LocalValue("UAAimUp");

				yawVelocity = yawVelocity + yawDiff * CAMERA_MSENS;
				pitchVelocity = pitchVelocity + pitchDiff * CAMERA_MSENS;

				vector newOrient = oldOrient;

				newOrient[0] = oldOrient[0] - Math.RAD2DEG * yawVelocity * timeslice;
				newOrient[1] = oldOrient[1] - Math.RAD2DEG * pitchVelocity * timeslice;

				yawVelocity *= CAMERA_SMOOTH;
				pitchVelocity *= CAMERA_SMOOTH;

				if( newOrient[1] < -89 )
					newOrient[1] = -89;
				if( newOrient[1] > 89 )
					newOrient[1] = 89;

				float rollStep = 0.35;

				if (COM_ALT())
					rollStep = 0.08;

				float rollChange = 0.0;

				if (KeyState(KeyCode.KC_LEFT))
					rollChange = -rollStep;

				if (KeyState(KeyCode.KC_RIGHT))
					rollChange = rollStep;
					
				float currentRoll = newOrient[2];
				currentRoll = currentRoll + rollChange;
				newOrient[2] = currentRoll;
				
				m_oCamera.SetOrientation(newOrient);
				m_TargetRoll = newOrient[2];
			}

			float zoomStep = 0.0025;

			if (COM_ALT())
				zoomStep = 0.0005;

			if (KeyState(KeyCode.KC_UP))
			{
				m_TargetFOV -= zoomStep;

				if (m_TargetFOV < 0.01)
					m_TargetFOV = 0.01;
			}

			if (KeyState(KeyCode.KC_DOWN))
			{
				m_TargetFOV += zoomStep;

				if (m_TargetFOV > 2.0)
					m_TargetFOV = 2.0;
			}

			float dist = 0.0;
			vector from = GetGame().GetCurrentCameraPosition();
	
			if ( m_Target ) 
			{
				vector targetPos;
				
				if ( m_Target.IsInherited( SurvivorBase ) ) 
				{
					targetPos = GetTargetCenter();
				}
				else 
				{
					vector pos = m_Target.GetPosition();
					pos[1] = GetGame().SurfaceY(pos[0], pos[2]);
					
					vector clippingInfo;
					vector objectBBOX;
					
					m_Target.GetCollisionBox(objectBBOX);
					
					pos[1] = (pos[1] - objectBBOX[1] + clippingInfo[1] - objectBBOX[1]) + 1.5;
					
					targetPos = pos;
				}
				
				if ( m_OrbitalCam ) 
				{
					m_oCamera.LookAt( targetPos );
				}
				
				dist = vector.Distance( from, targetPos );
				
				if ( m_FollowTarget ) 
				{
					if ( m_DistanceToObject == 0.0 )
					{
						m_DistanceToObject = vector.Distance(GetTargetCenter(), m_oCamera.GetPosition());
						m_CamOffset = vector.Direction( GetTargetCenter() , m_oCamera.GetPosition() );
						m_CamOffset.Normalize();
					}
					
					if ( m_OrbitalCam ) 
					{
						direction = vector.Direction( GetTargetCenter() , m_oCamera.GetPosition() );
						direction.Normalize();
						newPos = GetTargetCenter() + ( direction * m_DistanceToObject );
					} 
					else 
					{
						newPos = GetTargetCenter() + ( m_CamOffset * m_DistanceToObject );
					}
					
					m_oCamera.SetPosition( newPos );
					dist = m_DistanceToObject;
				}
			}
			else if ( m_TargetPos != vector.Zero ) 
			{
				vector lookDir = m_TargetPos - m_oCamera.GetPosition();
				float roll = m_oCamera.GetOrientation()[2];
				m_oCamera.SetDirection( lookDir );

				vector newRoll = m_oCamera.GetOrientation();
				newRoll[2] = roll;
				m_oCamera.SetOrientation(newRoll);
				dist = vector.Distance( from, m_TargetPos );
			}
			
		    if ( CAMERA_DOF )
			{
				if ( CAMERA_AFOCUS && !m_Target )
				{
					vector to = from + (GetGame().GetCurrentCameraDirection() * 9999);
					vector contact_pos;
					
					DayZPhysics.RaycastRV( from, to, contact_pos, NULL, NULL, NULL , NULL, NULL, false, false, ObjIntersectIFire);
					dist = vector.Distance( from, contact_pos );
				}
				if ( dist > 0 ) CAMERA_FDIST = dist;
				
				m_oCamera.SetFocus(CAMERA_FDIST, CAMERA_BLUR);
			}
		
		}
	}
	
	void IncCamSpeed() 
	{
		if ( m_oCamera ) 
		{
			if ( GetGame().GetUIManager().IsCursorVisible() ) 
			{
				return;
			}
			CAMERA_SPEED *= 1.2;
		}
	}
	
	void DecCamSpeed() 
	{
		if ( m_oCamera ) 
		{
			if ( GetGame().GetUIManager().IsCursorVisible() ) 
			{
				return;
			}
			
			CAMERA_SPEED *= 0.8;
			if ( CAMERA_SPEED < 0.001 ) 
			{
				CAMERA_SPEED = 0.001;
			}
		}
	}
	
	void HoldIncreaseSplineSpeed(float timeslice)
	{
		if (!m_SplineEnable) return;

		float step = 0.01;

		if (COM_ALT())
			step = 0.002;

		m_speedMultiplier += step;

		if (m_speedMultiplier > 10.0)
			m_speedMultiplier = 10.0;
	}

	void HoldDecreaseSplineSpeed(float timeslice)
	{
		if (!m_SplineEnable) return;

		float step = 0.01;

		if (COM_ALT())
			step = 0.002;

		m_speedMultiplier -= step;

		if (m_speedMultiplier < 0.1)
			m_speedMultiplier = 0.1;
	}

	void CameraSpeed() 
	{
		if ( m_oCamera ) 
		{
			if ( GetGame().GetUIManager().IsCursorVisible() ) 
			{
				return;
			}
			int i = GetMouseState( MouseState.WHEEL );

			if ( COM_ALT() ) 
			{
				vector ori = m_oCamera.GetOrientation();
				ori[2] = ori[2] - i*5;
				m_oCamera.SetOrientation( ori );
			}
			else 
			{
				float value = 1.2;
				if ( i < 0 ) 
				{
					value = 0.8;
				}

				CAMERA_SPEED *= value;
				if ( CAMERA_SPEED < 0.001 ) 
				{
					CAMERA_SPEED = 0.001;
				}
			}
		}
	}

	void Release() 
	{
		if ( m_oCamera ) 
		{
			if ( !m_OrbitalCam ) 
			{
				SetFreezeMouse( false );
			}
		}
	}

	void ZoomCamera()
	{
	}

	void FreezeCamera() 
	{
		if ( m_oCamera ) 
		{
			SetFreezeCam(!m_FreezeCam);
		}		
	}
	
	void FollowTarget()
	{
		if ( m_oCamera ) 
		{
			if ( m_Target || m_TargetPos != vector.Zero ) 
			{
				m_FollowTarget = !m_FollowTarget;
				SetFreezeMouse( m_FollowTarget );
				SetFreezeCam( m_FollowTarget );
				
				if ( !m_FollowTarget ) 
				{
					m_DistanceToObject = 0.0;
					m_CamOffset = vector.Zero;
				}
			}
		}		
	}
	
	void FreezePlayer()
	{
		if ( m_oCamera )
		{
			SetFreezePlayer( !m_FreezePlayer );
		}	
	}
	
	void ToggleOrbital() 
	{
		if ( m_oCamera )
		{
			if ( m_Target || m_TargetPos != vector.Zero ) 
			{
				m_OrbitalCam = !m_OrbitalCam;
				SetFreezeMouse(m_OrbitalCam);
				if (! m_OrbitalCam ) 
				{
					SetFreezeCam(false);
				}
			}
		}		
	}
	
	override void onKeyRelease( int key )
	{
		switch( key ) 
		{			
			case KeyCode.KC_W:
			case KeyCode.KC_A:
			case KeyCode.KC_S:
			case KeyCode.KC_D:
			case KeyCode.KC_Q:
			case KeyCode.KC_Z:
			{
				if ( m_oCamera )
				{
					if ( m_Target ) 
					{
						m_CamOffset = vector.Direction( GetTargetCenter() , m_oCamera.GetPosition() );
						m_CamOffset.Normalize();
						break;
					}
				}
			}
		}
	}
	
	override void onMouseButtonRelease( int button ) 
	{
		if ( m_oCamera ) 
		{
			if ( button == MouseState.RIGHT ) 
			{
				if ( !m_OrbitalCam ) 
				{
					SetFreezeMouse( false );
				}
			}
		}
	}
	
	override void onMouseButtonPress( int button ) 
	{
	}
	
	bool IsUsingCamera() 
	{
		return m_oCamera != NULL;
	}
	
	vector GetTargetCenter() 
	{
		vector targetPosition;
		
		if ( m_Target.IsInherited( SurvivorBase )) 
		{
			targetPosition = m_Target.GetPosition();
			targetPosition[1] = targetPosition[1] + m_TargetHeightOffset;
		}
		else 
		{
			targetPosition = m_Target.GetPosition();
			targetPosition[1] = GetGame().SurfaceY(targetPosition[0], targetPosition[2]);
			
			vector clippingInfo;
			vector objectBBOX;
			
			m_Target.GetCollisionBox(objectBBOX);
			
			targetPosition[1] = (targetPosition[1] - objectBBOX[1] + clippingInfo[1] - objectBBOX[1]) + m_TargetHeightOffset;
		}
		return targetPosition;
	}

	Object GetTargetObject() 
	{
		return m_Target;
	}

	vector GetTargetPos() 
	{
		return m_TargetPos;
	}

	void SetFreezePlayer( bool freeze )
	{
		m_FreezePlayer = freeze;
		
		PlayerBase player = COM_GetPB();
		if (!player) return;

		player.GetInputController().OverrideMovementSpeed( freeze, 0 );
		player.GetInputController().OverrideAimChangeX( freeze, 0 );
		player.GetInputController().OverrideAimChangeY( freeze, 0 );

		if ( freeze )
		{
			player.DisableSimulation(true);
		}
		else
		{
			player.DisableSimulation(false);
		}
	}

	void SetFreezeCam( bool freeze ) 
	{
		m_FreezeCam = freeze;
	}
	
	void SetFreezeMouse( bool freeze ) 
	{
		m_FreezeMouse = freeze;
	}
};
