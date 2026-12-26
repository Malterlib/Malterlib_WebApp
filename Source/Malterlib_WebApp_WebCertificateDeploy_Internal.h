// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#pragma once

#include "Malterlib_WebApp_WebCertificateDeploy.h"

#include <Mib/Cloud/SecretsManager>
#include <Mib/Concurrency/ActorSubscription>
#include <Mib/Concurrency/ActorSequencerActor>
#include <Mib/Concurrency/LogError>

namespace NMib::NWebApp
{
	using namespace NStr;
	using namespace NConcurrency;
	using namespace NContainer;
	using namespace NNetwork;
	using namespace NStorage;
	using namespace NCloud;
	using namespace NException;

	struct CWebCertificateDeployActor::CInternal : public CActorInternal
	{
		struct CDomainState
		{
			TCDistributedActor<CSecretsManager> m_SecretsManager;
			CHostInfo m_SecretsManagerHostInfo;
		};

		struct CDomain
		{
			DMibReturnsPart() CStr const &f_GetName() const;
			DMibReturnsPart() CDomainStatus const *f_GetCurrentStatus() const;
			CStr f_GetSecretFolder() const;

			CDomainSettings m_Settings;
			TCOptional<CDomainState> m_DomainState;
			CSequencer m_UpdateDomainSequencer{"WebCertificateDeployActor Domain {}"_f << f_GetName()};
			TCMap<CHostInfo, CDomainStatus> m_Statuses;
		};

		struct CSecretsManagerState
		{
			CActorSubscription m_ChangesSubscription;
		};

		CInternal
			(
				DMibOwnActor CWebCertificateDeployActor *_pThis
				, TCActor<CActorDistributionManager> const &_DistributionManager
				, TCActor<CDistributedActorTrustManager> const &_TrustManager
			)
		;

		TCFuture<void> f_SecretsManagerAddedWithRetry(TCDistributedActor<CSecretsManager> _SecretsManager, CTrustedActorInfo _Info);
		TCFuture<void> f_SecretsManagerAdded(TCDistributedActor<CSecretsManager> _SecretsManager, CTrustedActorInfo _Info);
		TCFuture<void> f_SecretsManagerRemoved(TCWeakDistributedActor<CActor> _SecretsManager, CTrustedActorInfo _ActorInfo);
		CExceptionPointer f_UpdateDomain_CheckPreconditions(CStr const &_DomainName, CDomain * &o_pDomain, CDomainState * &o_pDomainState);
		TCFuture<void> f_UpdateDomainForSecretsManager(CStr _DomainName, TCDistributedActor<CSecretsManager> _SecretsManager, CHostInfo _SecretsManagerHostInfo);
		TCFuture<void> f_UpdateDomainForAllSecretsManagers(CStr _DomainName);
		TCFuture<void> f_UpdateAllDomainsForAllSecretsManagers();
		CExceptionPointer f_UpdateDomain_CheckSecret(CSecretsManager::CSecretProperties const &_Properties, CSecretsManager::CSecretID const &_SecretID, bool _bCertificate);
		TCFuture<void> f_UpdateDomain_UpdateFiles(CStr _DomainName, CStr _CertificateType, CCertificateFilesSettings _FileSettings);
		TCFuture<void> f_UpdateDomain(CStr _DomainName);
		void f_UpdateDomainStatus(CDomain &o_Domain, CHostInfo const &_HostInfo, EStatusSeverity _Severity, CStr const &_Status);

		DMibOwnActor CWebCertificateDeployActor *m_pThis;
		TCActor<CActorDistributionManager> m_DistributionManager;
		TCActor<CDistributedActorTrustManager> m_TrustManager;
		TCTrustedActorSubscription<CSecretsManager> m_SecretsManagerSubscription;
		TCMap<TCWeakDistributedActor<CActor>, CStr> m_LastSecretsManagerError;
		TCSet<TCWeakDistributedActor<CActor>> m_RetryingSecretsManagers;

		CActorSubscription m_TimerSubscription;

		TCMap<TCWeakDistributedActor<CActor>, CSecretsManagerState> m_SecretsManagerStates;

		TCMap<CStr, CDomain> m_Domains;

		bool m_bStarted = false;
	};
}
