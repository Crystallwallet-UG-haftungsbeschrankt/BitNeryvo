# Compliance assessment and release checks

**Reviewed: 2 December 2026. Not an approval by legal counsel.** This overview distinguishes the current documentation and specifically identified case files from future software downloads and sales. Legal duties depend on the actual offering, provider role and date. An exception in one field of law does not automatically apply in another.

## Scope and assumptions

Crystallwallet UG (haftungsbeschränkt) is the provider of the official project according to the project instructions. This repository provides documentation and the identified [case package](../hardware/case/README.md): four STL geometries under the user-confirmed CC BY 4.0 decision and two Apache-2.0 SCAD addition scripts. It does not release production firmware, Windows programs, firmware source packages or devices. Builders obtain the Waveshare module themselves. Voluntary support is envisaged; later sales of enclosures, kits or finished devices require separate assessment.

Independent contributors, maintainers and the official provider have different roles. A personal GitHub account neither proves a separate provider role nor prevents contributions. Conversely, describing collaboration as voluntary does not remove employment or other legal obligations that may follow from its actual circumstances.

## Provider information and liability

[Section 5 DDG](https://www.gesetze-im-internet.de/ddg/__5.html) requires covered businesslike digital services to provide information including the company/legal form, address, representative, contact and register details, and applicable identification numbers where held. The company's official offering therefore includes an accessible [legal notice](../IMPRESSUM.md). Its public website confirms Amtsgericht Stuttgart, HRB 805581; an official register extract was not checked. Whether a VAT or German business identification number exists remains to be confirmed. A personal tax number is not published.

Liability for intent cannot be waived in advance under [section 276(3) BGB](https://www.gesetze-im-internet.de/bgb/__276.html). Standard terms are subject in particular to content and transparency review under [section 307 BGB](https://www.gesetze-im-internet.de/bgb/__307.html); [section 309, point 7 BGB](https://www.gesetze-im-internet.de/bgb/__309.html) restricts exclusions concerning injury to life, body or health and gross fault. Actual applicability and further limits depend on the contract. [DISCLAIMER.md](../DISCLAIMER.md) explains risks without imposing a blanket waiver of rights. Original licence texts remain unchanged.

## Product liability and transition

The previous [Product Liability Act](https://www.gesetze-im-internet.de/prodhaftg/) must be distinguished from possible contractual and tort claims. [Directive (EU) 2024/2853](https://eur-lex.europa.eu/legal-content/DE/TXT/?uri=OJ%3AL_202402853) expressly includes software and digital manufacturing files. Its exception for free and open-source software concerns development or supply outside a commercial activity. Free availability alone does not settle that question.

The German implementing legislation has been adopted according to the [official parliamentary record](https://dip.bundestag.de/vorgang/g/329483). The [EU Publications Office](https://op.europa.eu/de/publication-detail/-/publication/b96a2002-0ab4-4d82-989b-1e24360dff6d/language-de) records the German implementing publication dated 27 October 2026. It is not treated as merely a government draft.

The final enacted text was **downloaded directly as a PDF from recht.bund.de and textually checked** after the reading service failed to retrieve it: [BGBl. 2026 I No. 321](https://www.recht.bund.de/bgbl/1/2026/321/VO.html), law dated 22 October 2026, published 27 October 2026. **Article 17(1) sets 9 December 2026 as the commencement of the new product liability regime**; the separately identified Articles 2 and 5–16 take effect the day after publication under paragraph 2. **Section 23 of the new ProdHaftG preserves the previous law for products placed on the market or put into service up to and including 8 December 2026.** On the review date, 2 December 2026, the change has therefore been enacted but the new liability regime is not yet generally in effect. Record the applicable version for each future offering. This review does not constitute a complete legal interpretation of the EU corrigendum.

Publishing before a cutoff date does not give blanket protection to later versions, substantial modifications or newly distributed devices. Assess CAD files, executable firmware, Windows helpers and physical products according to their actual supply. Not every financial loss automatically falls within every product liability provision; possible bitcoin losses and other grounds of claim must not be described as either comprehensively covered or universally excluded.

The case review also considers the new Act's section 2, which expressly includes digital manufacturing files containing functional information for automated production. The software FOSS exception is not automatically extended to case CAD files. See [CAD_REVIEW.md](CAD_REVIEW.md).

## Cyber Resilience Act

Under [Regulation (EU) 2024/2847, Article 71](https://eur-lex.europa.eu/eli/reg/2024/2847/oj), the CRA generally applies from **11 December 2027**; **Article 14 applies from 11 September 2026**, and Chapter IV from 11 June 2026. Saying that the CRA is only relevant in 2027 would be incorrect for a covered offering. Transitional rules, particularly Article 69, must also be assessed.

The [European Commission's open-source guidance](https://digital-strategy.ec.europa.eu/en/policies/cra-open-source) distinguishes commercially supplied products, independent contributions to software outside the contributor's responsibility, and open-source software stewards. Being a UG, offering free downloads or accepting voluntary payments does not automatically establish a classification. Before supplying firmware/helpers, document monetisation, actual responsibility, distribution and any steward role. For covered products, implement already applicable reporting duties, the vulnerability process and later conformity/support duties as appropriate. The wallet has not been conclusively classified into a particular product category.

Passive enclosure geometry, executable firmware and electronic kits require separate scope assessments. The case-file package is not represented as CRA-certified.

## Product and distribution duties by offering

| Offering | Assessment / questions before expansion |
| --- | --- |
| Current project documentation | Provider information, accurate statements, content rights and security communication. Documentation alone does not establish a future device's conformity. |
| Source code, firmware, Windows helpers | Establish rights allocation, secure delivery, product liability/CRA scope and responsible roles separately. A signature is not a CE conformity assessment. |
| Case CAD/print files | CC BY 4.0 is confirmed for the four case geometries; scripts remain Apache-2.0. Preserve provenance and attribution and consider digital manufacturing files under product liability law. Third-party reference geometry and images are excluded. |
| Sale of a passive enclosure | Assess material, mechanical and use safety, consumer information and packaging duties. A passive enclosure is not automatically electrical equipment or subject to CE marking merely because it houses a wallet. |
| Electronic kit or finished device | Establish the actual configuration and manufacturer/importer/distributor role. Assess EMC, RoHS, any radio/battery requirements, general product safety, ElektroG, packaging and consumer/distance-selling duties. There is no blanket DIY/kit exemption. |

The [European Commission's CE guidance](https://single-market-economy.ec.europa.eu/single-market/goods/ce-marking_en) describes responsibility for conformity assessment and technical documentation. Determine which CE legislation applies to the actual product. [Section 3 ElektroG](https://www.gesetze-im-internet.de/elektrog_2015/__3.html) distinguishes equipment and market roles; redistributing a third-party module under one's own name or integrating it into a product requires its own assessment. Module documentation does not replace a whole-product assessment.

These additional regimes are review topics, not final applicability determinations. Before actual sales, check the then-current official versions of GPSR Regulation (EU) 2023/988, EMC/RoHS rules, any battery/radio rules, and packaging/consumer obligations. This document does not approve kit or device sales.

## Prioritised release checks

| Priority / trigger | Decision or evidence | Responsible party |
| --- | --- | --- |
| P1 — complete provider information | Confirm company/register details against current company evidence; establish whether VAT/business identification numbers exist | Company |
| P1 — each software/product release | Determine the applicable law by actual date and offering; apply the enacted transition and any relevant EU corrigendum to the facts | Company with qualified legal review |
| P1 — supply firmware/helpers | Determine CRA role, commercial context, product category and already applicable reporting duties | Company / release maintainers |
| P1 — distribute sources/binaries/assets | Complete third-party texts, specific build allocation, Trezor revision, runtimes and asset rights | Maintainers / rights owners |
| Case package — decision resolved | User confirmed rights and selected CC BY 4.0 for the four meshes; preserve attribution and Apache script allocation. Physical R6/R4 trial fitting remains unconfirmed | Rights holder / company / maintainer |
| P1 — offer enclosures/kits/devices for sale | Establish product scope, market role, safety assessment and applicable conformity, registration and consumer duties | Company |
| P2 — official responsibilities | Actually operate and document merge, signing, release and confidential reporting responsibilities | Company / maintainers |

Voluntary support does not establish tax deductibility, charitable status or eligibility to issue donation receipts. A CRA exception is not transferred without assessment to product liability, tax law or other distribution duties.

## Source record

All official websites described above as checked were accessed on **2 December 2026**. The legal-notice comparison and final Federal Law Gazette retrieval used direct HTTPS on that date after the search/reading service could not open those pages. The Gazette review specifically checked section 23 and Article 17, and the CAD follow-up checked section 2. Licence sources and local provenance records are described in [LICENSING.md](LICENSING.md), [CAD_REVIEW.md](CAD_REVIEW.md) and [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md). This English explanation does not replace the authoritative legal texts.
