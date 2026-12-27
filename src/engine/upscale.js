// Temporal upscaler: TAAUNode of three.js (MIT licence, (c) three.js authors) with an adjusted resolve step, marked "(changed)", for a world full of moving grass.
import TAAUNode from 'three/addons/tsl/display/TAAUNode.js';
import { smoothstep, float, Fn, uniform, uv, vec2, vec4, luminance, convertToTexture, ivec2, mix, context, OnBeforeRenderPipeline, OnAfterRenderPipeline, safeHalfFloat } from 'three/tsl';
import { clipAABB, flickerReduction, sampleCurrentDepth } from 'three/addons/tsl/utils/TAAUtils.js';

export class Upscale extends TAAUNode {
	constructor( ...a ) { super( ...a ); this.weight = uniform( .05 ); this.lockK = uniform( 0 ); this.fresh = uniform( .3 ); this.stillPx = uniform( .15 ); this.gamma = uniform( 1 ); this.depthT = uniform( .0005 ); }

	setup( builder ) {
		this.depthNode.build( builder );
		this.velocityNode.build( builder );
		this.beautyNode.build( builder );
		if ( builder.renderPipeline && ! builder.context.renderPipelineState.viewOffsetOwner ) {
			builder.context.renderPipelineState.viewOffsetOwner = this;
			OnBeforeRenderPipeline( () => {
				const beautyRenderTarget = ( this.beautyNode.isRTTNode ) ? this.beautyNode.renderTarget : this.beautyNode.passNode.renderTarget;
				const inputWidth = beautyRenderTarget.texture.width;
				const inputHeight = beautyRenderTarget.texture.height;
				this.setViewOffset( inputWidth, inputHeight );
			} );
			OnAfterRenderPipeline( () => {
				this.clearViewOffset();
			} );
		}
		const historyNode = this._historyTextureNode;
		// --- TAAU resolve ---
		//
		// For each output pixel, we map its position into input-pixel space,
		// find the closest jittered input sample, and reconstruct the current
		// color as a weighted sum of the 3×3 neighborhood around that sample.
		// The same samples supply the moments for variance clipping and the
		// color bounds for deringing.
		const resolve = Fn( () => {
			const uvNode = uv();
			const inputSize = this.beautyNode.size(); // ivec2
			const inputSizeF = vec2( inputSize );
			// output pixel center in input-pixel coordinates
			const pIn = uvNode.mul( inputSizeF );
			// the input sample at integer texel (m, n) was rendered at world
			// position (m + 0.5 + jitter). Solving for the closest tap gives:
			const closestTapF = pIn.sub( vec2( 0.5 ).add( this._jitterOffset ) ).round();
			const closestTap = ivec2( closestTapF );
			// depth dilation around the closest input tap
			const currentDepth = sampleCurrentDepth( this.depthNode, closestTapF, this._cameraNearFar );
			const closestDepth = currentDepth.get( 'closestDepth' );
			const closestPositionTexel = currentDepth.get( 'closestPositionTexel' );
			const farthestDepth = currentDepth.get( 'farthestDepth' );
			// reproject using the velocity sampled at the dilated depth tap
			const historyUV = this._reprojection.getHistoryUV( uvNode, closestPositionTexel ).toConst();
			const previousDepth = this._reprojection.getPreviousDepth( historyUV, this._cameraNearFar );
			// history validity
			const isValidUV = historyUV.greaterThanEqual( 0 ).all().and( historyUV.lessThanEqual( 1 ).all() );
			const isEdge = farthestDepth.sub( closestDepth ).greaterThan( this.edgeDepthDiff );
			const isDisocclusion = closestDepth.sub( previousDepth ).greaterThan( this.depthT );
			const hasValidHistory = isValidUV.and( isEdge.or( isDisocclusion.not() ) );
			// 9-tap Lanczos2 reconstruction and moment accumulation.
			let centerColor, sampleMin, sampleMax;
			const sumColor = vec4( 0 ).toVar();
			const sumWeight = float( 0 ).toVar();
			const moment1 = vec4( 0 ).toVar();
			const moment2 = vec4( 0 ).toVar();
			// size the kernel in output pixels while the history is valid (FSR 2)
			const kernelScale = hasValidHistory.select( vec2( historyNode.size() ).div( inputSizeF ).min( 1.99 ), vec2( 1 ) ).toConst();
			const offsets = [
				[ 0, 0 ],
				[ - 1, - 1 ], [ 0, - 1 ], [ 1, - 1 ],
				[ - 1, 0 ], [ 1, 0 ],
				[ - 1, 1 ], [ 0, 1 ], [ 1, 1 ]
			];
			for ( const [ x, y ] of offsets ) {
				const tap = closestTap.add( ivec2( x, y ) );
				const tapCenter = vec2( tap ).add( vec2( 0.5 ).add( this._jitterOffset ) );
				const delta = pIn.sub( tapCenter ).mul( kernelScale );
				const d2 = delta.dot( delta );
				// FSR 2's Lanczos2ApproxSq, factored as (1 - d²) (1 - d² / 4)³.
				const taper = d2.mul( 0.25 ).oneMinus().max( 0 );
				const w = d2.oneMinus().mul( taper.pow2() ).mul( taper );
				// Use safeHalfFloat() to prevent NaN, negative and infinite values from propagating.
				// The tap keeps its position for the weight, the read is clamped to the image.
				const c = safeHalfFloat( this.beautyNode.load( tap.clamp( ivec2( 0 ), ivec2( inputSize ).sub( 1 ) ) ) );
				if ( x === 0 && y === 0 ) {
					centerColor = c;
					sampleMin = c;
					sampleMax = c;
				} else {
					sampleMin = sampleMin.min( c );
					sampleMax = sampleMax.max( c );
				}
				sumColor.addAssign( c.mul( w ) );
				sumWeight.addAssign( w );
				moment1.addAssign( c );
				moment2.addAssign( c.pow2() );
			}
			// Negative lobes can cancel the central lobe. Fall back to the closest
			// sample for motion blending and bound ringing by the local color range.
			const hasCoverage = sumWeight.greaterThan( 1e-5 );
			const filtered = sumColor.div( sumWeight.max( 1e-5 ) ).clamp( sampleMin, sampleMax );
			// (changed) with little coverage the quotient is mostly its clamp, i.e. the darkest neighbour: single black dots. Go over to the closest sample before that
			const trust = sumWeight.smoothstep( .04, .4 ).toConst();
			const currentColor = mix( centerColor, filtered, trust );
			// variance clipping using the moments we just gathered
			const N = float( offsets.length );
			const mean = moment1.div( N );
			const motionFactor = uvNode.sub( historyUV ).mul( inputSizeF ).length().div( this.maxVelocityLength ).saturate();
			const varianceGamma = mix( 0.5, this.gamma, motionFactor.oneMinus().pow2() );
			const variance = moment2.div( N ).sub( mean.pow2() ).max( 0 ).sqrt().mul( varianceGamma );
			const minColor = mean.sub( variance );
			const maxColor = mean.add( variance );
			const historyColor = safeHalfFloat( historyNode.sample( historyUV ) );
			const clippedHistoryColor = clipAABB( mean.clamp( minColor, maxColor ), historyColor, minColor, maxColor );
			// Current weight. Under TAAU a single input frame covers less of
			// the output grid, so the baseline current weight is lower than
			// in standard TRAA to give the accumulator more frames to fill
			// in sub-pixel detail. Motion still biases toward the current
			// frame to keep disoccluded and fast-moving pixels responsive.
			const currentLuma = luminance( currentColor.rgb );
			const meanLuma = luminance( mean.rgb ).toConst();
			const thinFeature = currentLuma.sub( meanLuma ).abs().div( meanLuma ).smoothstep( 0, 0.2 );
			// Gate the lock by a two-sided depth change check. The
			// existing `isDisocclusion` is one-sided (only fires when
			// the scene moves farther), but new geometry appearing
			// closer also makes the history stale.
			const isDepthChanged = closestDepth.sub( previousDepth ).abs().greaterThan( this.depthT );
			const canLock = isValidUV.and( isDepthChanged.not() );
			// (changed) only what stands still on the screen may keep its old colour unchecked: moving grass left dark dots behind
			const moved = uvNode.sub( historyUV ).mul( vec2( historyNode.size() ) ).length();
			const lock = canLock.select( thinFeature.mul( smoothstep( this.stillPx.mul( .3 ), this.stillPx, moved ).oneMinus() ).mul( this.lockK ), float( 0 ) );
			const lockedHistoryColor = mix( clippedHistoryColor, historyColor, lock );
			// Scale coverage by the pixel area ratio and reject nonpositive sums.
			const sampleWeight = hasCoverage.select( sumWeight.mul( kernelScale.x.mul( kernelScale.y ) ), 0 );
			const currentWeight = sampleWeight.mul( this.weight ).toVar();
			currentWeight.addAssign( motionFactor.mul( mix( .35, 1, trust ) ) );
			// (changed) a place that was just uncovered takes a good part of the new picture, not all of it: the old colour is clipped to its surroundings anyway, and single raw pixels flicker
			currentWeight.assign( isValidUV.select( hasValidHistory.select( currentWeight, currentWeight.max( this.fresh ) ).saturate(), 1 ) );
			return flickerReduction( currentColor, lockedHistoryColor, currentWeight );
		} );
		// materials
		const sharedContext = context( builder.getSharedContext() );
		this._resolveMaterial.contextNode = sharedContext;
		this._resolveMaterial.fragmentNode = resolve();
		this._seedMaterial.contextNode = sharedContext;
		this._seedMaterial.fragmentNode = this.beautyNode.sample( uv() );
		return this._textureNode;
	}

}
export const upscale = ( beauty, depth, velocity, camera ) => new Upscale( convertToTexture( beauty ), depth, velocity, camera );
