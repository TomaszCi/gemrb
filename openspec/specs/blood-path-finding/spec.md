# blood-path-finding Specification

## Purpose

Keep the search map of an area, and find paths and lines on it as C++ does.

## Requirements

### Requirement: R233 Search map
The search map SHALL hold terrain, doors, actors, material, height and light of each tile, and the cells that actors block.

#### Scenario: T567 Maps drawn as text
- **GIVEN** the drawings of `SearchMapBuilder.h`
- **WHEN** the ported tests run: `SearchMapBuilderTest.ParsesTerrainCharacters`, `SearchMapBuilderTest.RejectsMalformedMaps`, `SearchMapBuilderTest.ParsesActorCharacters`, `SearchMapBuilderTest.ParsesWaypointGlyphs`, `SearchMapBuilderTest.RealStateWinsOverWaypoints`, `SearchMapBuilderTest.RejectsDuplicateOrMissingWaypoints`, `SearchMapBuilderTest.ReadsBackTheDrawnActors`, `SearchMapBuilderTest.RejectsOutOfRangeActorIndex`, `SearchMapBuilderTest.PaintsActorFootprintsFromGlyphs`, `SearchMapBuilderTest.DrawsWaypointsApartFromTheStepsBetweenThem`, `SearchMapBuilderTest.RendersFlagsBackToGlyphs`, `SearchMapBuilderTest.TerrainRoundTrips`
- **THEN** all of their assertions hold

#### Scenario: T568 Marks of actors
- **GIVEN** drawn maps with actors of all 8 circle sizes
- **WHEN** the ported tests run: `TilePropsTest.PaintSearchMapKeepsActorsOffWalls`, `TilePropsTest.PaintSearchMapClearsPreviousActorMark`, `TilePropsTest.ActorMarkOnTravelRendersApartFromOneOnPlainFloor`, `TilePropsTest.ClearingAnActorKeepsAnOverlappingNeighbourMarked`, `TilePropsTest.FootprintsOfCircleSizeOne`, `TilePropsTest.FootprintsOfCircleSizeTwo`, `TilePropsTest.FootprintsOfCircleSizeThree`, `TilePropsTest.FootprintsOfCircleSizeFour`, `TilePropsTest.FootprintsOfCircleSizeFive`, `TilePropsTest.FootprintsOfCircleSizeSix`, `TilePropsTest.FootprintsOfCircleSizeSeven`, `TilePropsTest.FootprintsOfCircleSizeEight`, `TraversabilityTest.DrawnActorsPopulateTheCache`, `TraversabilityTest.ActorTokensLandOnTheActorsCircle`, `TraversabilityTest.BumpableActorsBlockOnlyWhenActorsAreBlocking`, `TraversabilityTest.UnbumpableActorAlwaysBlocks`, `TraversabilityTest.ActorIgnoresItsOwnCell`
- **THEN** all of their assertions hold
- **AND** a tile outside of the map is impassable, with material 0, height 128 and light 0 before conversion

### Requirement: R234 Lines
Questions about sight and walking SHALL look at exactly the tiles that the line between two points crosses.

#### Scenario: T569 Sight and walking along a line
- **GIVEN** drawn maps with walls, doors and joints
- **WHEN** the ported tests run: `PathFinderTest.IsLineWalkableRespectsGeometry`, `PathFinderTest.WallStaysSolidWithActorsAlongIt`, `PathFinderTest.ActorBlocksOnlyWhenActorsAreBlocking`, `PathFinderTest.AWallAlwaysBlocksSight`, `PathFinderTest.AWallIsAlwaysSeenOnTheNavmapLine`, `PathFinderTest.APlainDoorIsSeenThroughWhereverItStands`, `PathFinderTest.AnOpaqueDoorBlocksSightWhereverItStands`, `PathFinderTest.SamePointIsVisibleToItself`, `PathFinderTest.OpenCorridorIsVisible`, `PathFinderTest.HorizontalVerticalAndDiagonalLinesAreVisible`, `PathFinderTest.WallRightNextToStartBlocks`, `PathFinderTest.WallRightNextToTargetBlocks`, `PathFinderTest.AdjacentTilesAreVisible`, `PathFinderTest.SingleTileWallBlocksSight`, `PathFinderTest.ThickWallBlocksSight`, `PathFinderTest.SightPassesThroughDiagonalWallJoints`, `PathFinderTest.WalkingThreadsDiagonalWallJoints`, `PathFinderTest.WalkingRoundsASingleCornerDiagonally`, `PathFinderTest.LineQueriesFollowTheRealSegment`, `PathFinderTest.NavmapPixelLOSUsesTheSameTileWalk`, `PathFinderTest.ShallowLineSeesPastAWallBesideTheSegment`, `PathFinderTest.ShallowLineReportsTheWallUnderTheStaircase`, `PathFinderTest.TheCornerRegionBetweenEndpointsIsThreeTiles`, `PathFinderTest.TheOneTileTheRasterLineRoundsAway`, `PathFinderTest.TheWallOnTheDiagonalIsNotSteppedOver`, `PathFinderTest.AdjustPositionFindsPassableGround`, `PathFinderTest.LinePathStopsPassesOrReboundsAtAWall`, `PathFinderTest.DISABLED_AReboundedLineDoesNotEndWhereAnUnimpededOneWould`, `PathFinderTest.LineEndIsClampedToTheMap`
- **THEN** all of their assertions hold, and the disabled one is an expected failure

### Requirement: R235 Finding a path
`find_path` SHALL give the same nodes and orientations as `PathFinder::FindPath`.

#### Scenario: T570 Paths on drawn maps
- **GIVEN** drawn maps
- **WHEN** the ported tests run: `FindPathTest.WalksAnOpenCorridor`, `FindPathTest.RoutesAroundABarrier`, `FindPathTest.WillNotEnterASealedRoom`, `FindPathTest.RespectsActorSize`, `FindPathTest.PathLongDiagonalBreaksAtTheSlit`, `FindPathTest.PathUTurn`, `FindPathTest.MinDistanceEndsTheRouteShortOfTheGoal`, `FindPathTest.MinDistanceWaitsForSightOfTheGoalWithPFSight`, `FindPathTest.DISABLED_MinDistanceStillStopsShortWhenTheClickWasIntoRock`, `FindPathTest.ClickIntoAThinWallLandsOnTheCallersSide`, `FindPathTest.DISABLED_ClickIntoAThickWallStopsAgainstTheNearFace`, `FindPathTest.ClickWhoseAdjustmentLandsOnTheCallerGivesNoPath`, `FindPathTest.ClickOnAnActorEndsBesideIt`, `FindPathTest.BigActorClickingIntoANookStopsInTheOpen`, `FindPathTest.ShutDoorBlocksTheOnlyCorridorUntilItOpens`, `FindPathTest.RoutesAcrossATravelTile`, `FindPathTest.WaypointsFaceAlongTheirLegs`, `FindPathTest.BackAwayTurnsNearlyCollinearWaypointsRound`, `FindPathTest.BackAwayLeavesSharpCornersAlone`, `FindPathTest.DISABLED_BackAwayFacesTheThreatOnAStraightRetreat`, `FindPathTest.SerpentineMazeForcesTheAStarFallback`, `FindPathTest.FindsTheWayIntoAConcaveTrap`, `FindPathTest.RunsDoNotLeakIntoEachOther`, `FindPathTest.DegenerateRequests`, `FindPathTest.TheSlitTakesTheSizesWhoseStandingFootprintFits`, `FindPathTest.AJointIsReachableEvenThoughItIsNotFourConnected`, `FindPathTest.ARockFlankedJointIsReachableFromEveryPixelOfItsTiles`, `FindPathTest.EveryJointLinksFromEveryPixelOfItsTiles`, `FindPathTest.ACornerBetweenTwoWallFacesIsWalked`, `FindPathTest.RoundingAnObstacleLeavesNoStubLeg`, `FindPathTest.AOneTileWideDiagonalPassageIsWalkable`, `FindPathTest.ADiagonalStepIsNotAsCheapAsAStraightOne`
- **THEN** all of their assertions hold, and the disabled ones are expected failures

#### Scenario: T571 Joints from the games
- **GIVEN** the drawings of all parameters of the C++ tests, which run in a loop with their names in the messages
- **WHEN** the ported tests run: `SmoverriJointTest.IsReachableWithoutTheSearchmapOverride`, `SmoverriJointTest.IsReachableBackwardsThroughTheJoint`, `SmoverriJointTest.IsWalkableOnceTheSearchmapOverrideOpensTheJoint`, `MixedFlankJointTest.OneWallFaceBesideACornerDoesNotRefuseIt`, `WallFaceCornerTest.IsWalked`
- **THEN** all of their assertions hold for every parameter

#### Scenario: T572 Random maps
- **GIVEN** 400 random maps with walls, doors and actors, sizes 1 to 8, minimum distances and all flags, and the search maps of the two demo areas
- **WHEN** a Blood test finds a path, adjusts positions, runs away and follows straight lines in each of them
- **THEN** every node equals that of C++
- **AND** a benchmark gives the time of a search across `ar0100`, which the report of the review compares with C++

### Requirement: R236 Requests for paths
Requests SHALL run on the main thread, either at once or when the tick ends, without loss of a request that is still wanted.

#### Scenario: T573 Life of a request
- **GIVEN** the modes `Immediate` and `Queued`
- **WHEN** a Blood test asks for paths of several priorities, asks again for the same actor, cancels one, removes an actor and an area with waiting requests, and leaves one unanswered for 60 ticks
- **THEN** `Immediate` gives the path in the same tick. `Queued` searches at the end of the tick, so that the actor takes the path in the next one. Higher priorities and older requests come first, and a second request replaces the first. A request that is cancelled or whose actor or area is gone gives no result, one that is unanswered for 60 ticks gives a path without nodes, as in C++, and an actor never waits for a request that is gone
- **AND** the 8 tests of the open set stay green in `gemrb.collections`: `BucketPriorityQueueTest.SurvivesManySameCostPushes`, `BucketPriorityQueueTest.SurvivesManySameCostPushesAtScale`, `BucketPriorityQueueTest.OverfullBucketDoesNotCorruptItsNeighbour`, `BucketPriorityQueueTest.PopsInExactCostOrder`, `BucketPriorityQueueTest.PopsInExactCostOrderUnderHeavyCollision`, `BucketPriorityQueueTest.SecondPushForACellMovesItRatherThanDuplicating`, `BucketPriorityQueueTest.RepeatedDecreaseKeysDoNotConsumeStorage`, `BucketPriorityQueueTest.ClearFullyResetsAcrossSearches`
