// water_ring.inc.c

static f32 water_ring_calc_mario_dist(void) { // ring_inter
    f32 marioDistX = o->oPosX - gMarioObject->header.gfx.pos[0];
    f32 marioDistY = o->oPosY - (gMarioObject->header.gfx.pos[1] + 80.0f);
    f32 marioDistZ = o->oPosZ - gMarioObject->header.gfx.pos[2];
    f32 marioDistInFront = marioDistX * o->oWaterRingNormalX + marioDistY * o->oWaterRingNormalY
                           + marioDistZ * o->oWaterRingNormalZ;

    return marioDistInFront;
}

static void water_ring_init(void) { // ring_main_init
    cur_obj_init_animation(0);
    o->oWaterRingScalePhaseX = (s32)(random_float() * 4096.0f) + 0x1000;
    o->oWaterRingScalePhaseY = (s32)(random_float() * 4096.0f) + 0x1000;
    o->oWaterRingScalePhaseZ = (s32)(random_float() * 4096.0f) + 0x1000;

    //! This normal calculation assumes a facing yaw of 0, which is not the case
    //  for the manta ray rings. It also errs by multiplying the normal X by -1.
    //  This cause the ring's orientation for the purposes of collision to be
    //  different than the graphical orientation, which means that Mario won't
    //  necessarily collect a ring even if he appears to swim through it.
    o->oWaterRingNormalX = coss(o->oFaceAnglePitch) * sins(o->oFaceAngleRoll) * -1.0f;
    o->oWaterRingNormalY = coss(o->oFaceAnglePitch) * coss(o->oFaceAngleRoll);
    o->oWaterRingNormalZ = sins(o->oFaceAnglePitch);

    o->oWaterRingMarioDistInFront = water_ring_calc_mario_dist();

    // Adding this code will alter the ring's graphical orientation to align with the faulty
    // collision orientation:
    //
    // o->oFaceAngleYaw = 0;
    // o->oFaceAngleRoll *= -1;
}

void bhv_jet_stream_water_ring_init(void) { // s_ring_init
    water_ring_init();
    o->oOpacity = 70;
    cur_obj_init_animation(0);
    o->oFaceAnglePitch = 0x8000;
}

static void water_ring_check_collection(f32 avgScale, struct Object *ringManager) { // RingPlayerCheck (modified)
    f32 marioDistInFront = water_ring_calc_mario_dist();

    if (!is_point_close_to_object(o, gMarioObject->header.gfx.pos[0],
                                  gMarioObject->header.gfx.pos[1] + 80.0f,
                                  gMarioObject->header.gfx.pos[2], (avgScale + 0.2) * 120.0)) {
        o->oWaterRingMarioDistInFront = marioDistInFront;
        return;
    }

    if (o->oWaterRingMarioDistInFront * marioDistInFront < 0.0f) {
        struct Object *ringSpawner = o->parentObj;

        if (ringSpawner != NULL) {
            ringSpawner->oWaterRingSpawnerRingsCollected++;
        }

        o->oAction = WATER_RING_ACT_COLLECTED;
    }

    o->oWaterRingMarioDistInFront = marioDistInFront;
}

static void water_ring_set_scale(f32 avgScale) { // RingScaling
    o->header.gfx.scale[0] = sins(o->oWaterRingScalePhaseX) * 0.1 + avgScale;
    o->header.gfx.scale[1] = sins(o->oWaterRingScalePhaseY) * 0.5 + avgScale;
    o->header.gfx.scale[2] = sins(o->oWaterRingScalePhaseZ) * 0.1 + avgScale;
    o->oWaterRingScalePhaseX += 0x1700;
    o->oWaterRingScalePhaseY += 0x1700;
    o->oWaterRingScalePhaseZ += 0x1700;
}

static void water_ring_act_collected(void) { // RingRemove
    f32 avgScale = (f32) o->oTimer * 0.2 + o->oWaterRingAvgScale;

    if (o->oTimer > 20) {
        o->activeFlags = ACTIVE_FLAG_DEACTIVATED;
    }

    o->oOpacity -= 10;
    if (o->oOpacity < 0) {
        o->oOpacity = 0;
    }

    water_ring_set_scale(avgScale);
}

void water_ring_act_not_collected(void) { // RingEvent (modified)
    f32 avgScale = 1.5f;

    //! In this case ringSpawner and ringManager are the same object,
    //  because the Jet Stream Ring Spawner is its own parent object.
    struct Object *ringSpawner = o->parentObj;
    struct Object *ringManager = ringSpawner->parentObj;

    if (ringSpawner->oWaterRingSpawnerRingsCollected == 4) {
        o->oOpacity = sins(o->oTimer * 0x1000) * 100.0f + 150.0f;
    } else {
        o->oOpacity = 70;
    }

    water_ring_check_collection(avgScale, ringManager);
    water_ring_set_scale(avgScale);

    set_object_visibility(o, 5000);

    o->oWaterRingAvgScale = avgScale;
}

void bhv_jet_stream_water_ring_loop(void) { // s_ring_event
    switch (o->oAction) {
        case WATER_RING_ACT_NOT_COLLECTED:
            water_ring_act_not_collected();
            break;

        case WATER_RING_ACT_COLLECTED:
            water_ring_act_collected();
            break;
    }
}

void water_ring_spawner_act_inactive(void) { // oya_ring_make (modified)
    //! The Jet Stream Ring Spawner is its own parent object. The code may have been copied
    //  from the Manta Ray, which spawns rings but also has a Ring Manager object as its
    //  parent. The Jet Stream Ring Spawner functions as both a spawner and a Ring Manager.
    struct Object *currentObj = o->parentObj;
    s32 i;

    if (o->oTimer == 0) {
        currentObj->oWaterRingMgrNextRingIndex = 1;
        currentObj->oWaterRingMgrLastRingCollected = 0;
        o->oWaterRingSpawnerRingsCollected = 0;

        for (i = 0; i < 5; i++) {
            struct Object *waterRing = spawn_object(o, MODEL_WATER_RING, bhvJetStreamWaterRing);

            waterRing->oWaterRingIndex = currentObj->oWaterRingMgrNextRingIndex;
            waterRing->oPosY += 200.0f + (i * 375.0f);

            currentObj->oWaterRingMgrNextRingIndex++;
        }
    }
}

void bhv_jet_stream_ring_spawner_loop(void) { // s_ring_main (modified)
    switch (o->oAction) {
        case JS_RING_SPAWNER_ACT_ACTIVE:
            water_ring_spawner_act_inactive();

            if (o->oWaterRingSpawnerRingsCollected == 5) {
                // No mist particles and spawns the star directly
                spawn_object_abs_with_rot(o, 0, MODEL_STAR, bhvStar, 3400, -3200, -500, 0, 0, 0);
                o->oAction = JS_RING_SPAWNER_ACT_INACTIVE;
            }
            break;

        case JS_RING_SPAWNER_ACT_INACTIVE:
            break;
    }
}

// No manta ray water rings
